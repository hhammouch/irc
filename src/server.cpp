#include "../includes/server.hpp"
#include <netinet/tcp.h>

Server::Server(int port, const std::string &password) : _port(port), _password(password), _serverFd(-1), _acceptRetry(0){}


void Server::cleanup(bool closeServer){
	if (closeServer) std::cout << "server cleanup.\n";
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		close(it->first);
	_channels.clear();
	_clients.clear();
	_pollfds.clear();
	if (closeServer && _serverFd >= 0) {
		close(_serverFd);
		_serverFd = -1;
	}
	if (!closeServer) {
		// Reuse the vector's existing capacity after an allocation failure.
		struct pollfd pfd = {_serverFd, POLLIN, 0};
		_pollfds.push_back(pfd);
	}
}

Server::~Server() {
	cleanup();
}

void Server::socketSetup()
{
	//TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP)
	_serverFd = socket(AF_INET, SOCK_STREAM, 0);
	if(_serverFd < 0)
		throw std::runtime_error("socket() failed");
	int opt = 1;
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) //reusead the port
		throw std::runtime_error("setsockopt() failed");
	if (fcntl(_serverFd, F_SETFL, O_NONBLOCK) < 0)
		throw std::runtime_error("fcntl() failed");
	
	struct sockaddr_in  addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY; // listen on all interfaces (0.0.0.0)
	addr.sin_port = htons(_port); // convert port to network byte order
	if (bind(_serverFd, (struct sockaddr*) &addr, sizeof(addr)) < 0)
		throw std::runtime_error("bind() failed — is the port already in use?");
	if (listen(_serverFd, SOMAXCONN) < 0)
		throw std::runtime_error("listen() failed");
	
	struct pollfd	pfd;
	pfd.fd = _serverFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);
	
	std::cout << "Server listening on port " << _port << std::endl;
}
void Server::runServer()
{
	socketSetup();
	std::cout << "Waiting for connections..." << std::endl;
	while (g_running)
	{
		try {
		// Defer removal until no command is holding a client/channel reference.
		std::map<int, Client>::iterator current = _clients.begin();
		while (current != _clients.end()) {
			std::map<int, Client>::iterator it = current++;
			if (it->second.queueExceeded())
				removeClient(it->first, "Send queue exceeded");
			else if (it->second.isClosing() && std::time(NULL) - it->second.closingAt() >= 5)
				removeClient(it->first, "Closing connection");
		}
		for (size_t i = 0; i < _pollfds.size(); i++) {
			if (_pollfds[i].fd == _serverFd) {
				_pollfds[i].events = std::time(NULL) >= _acceptRetry ? POLLIN : 0;
				continue;
			}
			std::map<int, Client>::iterator it = _clients.find(_pollfds[i].fd);
			if (it == _clients.end()) continue;
			_pollfds[i].events = it->second.isReadClosed() ? 0 : POLLIN;
			if (!it->second.getOutBuffer().empty() || it->second.isClosing())
				_pollfds[i].events |= POLLOUT;
		}

		int	ret = poll(&_pollfds[0], _pollfds.size(), 1000);
		if (ret < 0)
		{
			if (!g_running)
				break;
			if (errno == EINTR) continue;
			throw std::runtime_error("poll() failed");
		}
		// check sockets for events
		for (size_t i = 0; i < _pollfds.size(); i++)
		{
			if (_pollfds[i].revents == 0)
				continue;
			const int fd = _pollfds[i].fd;
			const short events = _pollfds[i].revents;
			const size_t sizeBefore = _pollfds.size();
			std::map<int, Client>::iterator client = _clients.find(fd);
			if (client != _clients.end() && client->second.isClosing()
				&& client->second.getOutBuffer().empty() && !(events & POLLIN)) {
				removeClient(fd);
				i--;
				continue;
			}
			if ((events & (POLLERR | POLLNVAL)) || ((events & POLLHUP) && !(events & POLLIN)))
			{
				if (_pollfds[i].fd == _serverFd)
					throw std::runtime_error("Server socket error");
				removeClient(_pollfds[i].fd, "Connection closed");
				i--;
				continue;
			}
			if(events & POLLIN)
			{
				if (_pollfds[i].fd == _serverFd)
					acceptClient();
				else
					receiveData(fd);
			}
			// QUIT/recv errors may erase this entry and shift the vector.
			if (_pollfds.size() < sizeBefore) {
				i--;
				continue;
			}
			if(events & POLLOUT)
			{
				sendData(fd);
				if (_pollfds.size() < sizeBefore) i--;
			}
		}
		} catch (const std::bad_alloc &) {
			// Partly completed mutations cannot safely keep their clients alive.
			cleanup(false);
		}
	}
	std::cout << "Server stopped." << std::endl;
}

void Server::acceptClient()
{
	struct sockaddr_in	clientAddr;
	socklen_t	len = sizeof(clientAddr);

	int	clientFd = accept(_serverFd, (struct sockaddr*) &clientAddr, &len);
	if (clientFd < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
			return ;
		_acceptRetry = std::time(NULL) + 1;
		std::cerr << "accept() failed" << std::endl;
		return ;
	}

	if (_clients.size() >= Limits::clients) {
		close(clientFd);
		return;
	}
	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0) {
		std::cerr << "fcntl() failed on client socket" << std::endl;
		close(clientFd);
		return;
	}
	
	int noDelay = 1;
	setsockopt(clientFd, IPPROTO_TCP, TCP_NODELAY, &noDelay, sizeof(noDelay));
	char	ipStr[INET_ADDRSTRLEN] = "127.0.0.1";
	inet_ntop(AF_INET, &clientAddr.sin_addr, ipStr, INET_ADDRSTRLEN);

	try {
	Client newClient(clientFd);
	newClient.setHostname(std::string(ipStr));
	_clients.insert(std::make_pair(clientFd, newClient));

	struct pollfd	pfd;
	pfd.fd = clientFd;
	pfd.events = POLLIN; // watch for incoming data
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	} catch (...) {
		_clients.erase(clientFd);
		close(clientFd);
		throw;
	}
	std::cout << "New client connected: fd= " << clientFd << " ip= " << ipStr << std::endl;
}

void Server::receiveData(int fd)
{
	char buf[512]; // max of irc messages is 512 bytes
	int bytes = recv(fd, buf, sizeof(buf) - 1, 0);

	if (bytes < 0){
		if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
			removeClient(fd);
		return;
	}
	buf[bytes] = '\0';
	//find this client
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it == _clients.end())
		return;
	Client &client = it->second;
	if (bytes == 0) {
		client.setReadClosed();
		client.setClosing();
		return;
	}
	// Drain pending input during closure so TCP does not reset before replies arrive.
	if (client.isClosing()) return;

	client.appendBuffer(std::string(buf, bytes));

	std::string &buffer = client.getBuffer();
	std::vector<std::string> messages = _parser.extractMessages(buffer);

	for (size_t i = 0; i < messages.size(); i++)
	{
		std::string &line = messages[i];
		if (!line.empty() && line[line.size() - 1] == '\n') line.erase(line.size() - 1);
		if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
		if (line.size() > Limits::line || line.find('\0') != std::string::npos
			|| line.find('\r') != std::string::npos) {
			closeAfterReply(client, "Invalid or oversized IRC line");
			return;
		}
		if (messages[i].find_first_not_of(' ') == std::string::npos)
			continue;

		processLine(client, messages[i]);

		//Check if client still exists
		it = _clients.find(fd);
		if (it == _clients.end() || it->second.isClosing() || it->second.queueExceeded())
			return;
	}
	if (buffer.size() > Limits::line
		&& !(buffer.size() == Limits::line + 1 && buffer[buffer.size() - 1] == '\r'))
		closeAfterReply(client, "IRC line too long");
}

void Server::removeClient(int fd, const std::string& reason)
{
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it != _clients.end())
	{
		Client &client = it->second;

		std::set<int> notified;
		notified.insert(fd);
		const std::vector<std::string> &chans = client.getChannels();
		for (size_t i = 0; i < chans.size(); i++)
		{
			std::map<std::string, Channel>::iterator ch = _channels.find(chans[i]);
			if (ch != _channels.end())
			{
				std::string quitMsg = client.getPrefix() + " QUIT :" + reason + "\r\n";
				const std::map<int, Client*> &members = ch->second.getMembers();
				for (std::map<int, Client*>::const_iterator peer = members.begin(); peer != members.end(); ++peer)
					if (notified.insert(peer->first).second)
						sendReply(peer->first, quitMsg);
				ch->second.removeMember(fd);
				if (ch->second.isEmpty())
					_channels.erase(ch);
			}
		}

		// Unused invitations must also be removed before the OS can reuse this fd.
		for (std::map<std::string, Channel>::iterator ch = _channels.begin(); ch != _channels.end(); ++ch)
			ch->second.removeInvite(fd);
		_clients.erase(it);
	}

	for (std::vector<struct pollfd>::iterator it = _pollfds.begin(); it != _pollfds.end(); ++it)
	{
		if (it->fd == fd)
		{
			_pollfds.erase(it);
			break;
		}
	}

	close(fd);
	std::cout << "Client disconnected: fd= " << fd << std::endl;
}

void Server::processLine(Client &client, const std::string &line) {
	ParsedCmd cmd = _parser.parse(line);

	std::string command = cmd.getName();
	const std::vector<std::string>& params = cmd.getParams();

	if (!cmd.isValid()) {
		if (command != "NOTICE") numeric(client, "421", replyNick(command) + " :Malformed command");
		return;
	}
	if (command == "CAP") {
		cmdCap(client, params);
		return;
	}
	if (command == "PASS") {
		cmdPass(client, params);
		return;
	}
	if (command == "NICK") {
		cmdNick(client, params);
		return;
	}
	if (command == "USER") {
		cmdUser(client, params);
		return;
	}


	if (command == "QUIT") {
		std::string reason = params.empty() ? "Client Quit" : params[0];
		removeClient(client.getFd(), reason);
		return;
	}
	if (command == "PONG") return;
	if (command == "PING") {
		if (params.empty() || params[0].empty()) {
			numeric(client, "409", ":No origin specified");
			return;
		}
		sendReply(client.getFd(), ":ircserv PONG ircserv :" + (params.empty() ? "" : params[0]) + "\r\n");
		return;
	}

	// ALL COMMANDS BELOW REQUIRE REGISTRATION
	if (!client.isRegistered()) {
		if (command == "NOTICE") return;
		sendReply(client.getFd(), ":ircserv 451 * :You have not registered\r\n");
		return;
	}

	if (command == "PRIVMSG") {
		cmdPrivmsg(client, params);
		return;
	}
	if (command == "NOTICE") {
		cmdNotice(client, params);
		return;
	}

	if (command == "JOIN") {
		cmdJoin(client, params);
		return;
	}
	if (command == "PART") {
		cmdPart(client, params);
		return;
	}

	if (command == "TOPIC") {
		cmdTopic(client, params);
		return;
	}
	if (command == "KICK") {
		cmdKick(client, params);
		return;
	}
	if (command == "INVITE") {
		cmdInvite(client, params);
		return;
	}

	if (command == "MODE") {
		cmdMode(client, params);
		return;
	}
	if (command == "NAMES") { cmdNames(client, params); return; }
	if (command == "LIST") { cmdList(client, params); return; }
	if (command == "WHO") { cmdWho(client, params); return; }
	if (command == "WHOIS") { cmdWhois(client, params); return; }
	if (command == "MOTD") { cmdMotd(client); return; }
	if (command == "VERSION") { numeric(client, "351", "ft_irc-1.0 ircserv :42 IRC server"); return; }
	sendReply(client.getFd(), ":ircserv 421 " + client.getNickname() 
		+ " " + command + " :Unknown command\r\n");
}

void Server::sendReply(int fd, const std::string &msg) {
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it != _clients.end())
		it->second.appendOutBuffer(msg);
}

void Server::sendData(int fd) {
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it == _clients.end()) return;

	std::string &buffer = it->second.getOutBuffer();
	if (buffer.empty()) return;

	int bytes = send(fd, buffer.c_str(), std::min(buffer.size(), static_cast<size_t>(16384)), 0);
	if (bytes <= 0) {
		if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) return;
		std::cerr << "send() failed to fd=" << fd << std::endl;
		removeClient(fd);
		return;
	}
	buffer.erase(0, bytes);
}

void Server::sendToChannel(Channel &chan, const std::string &msg, int excludeFd) {
	const std::map<int, Client*> &members = chan.getMembers();
	for (std::map<int, Client*>::const_iterator it = members.begin();
		 it != members.end(); ++it) {
		if (it->first != excludeFd)
			sendReply(it->first, msg);
	}
}


void Server::closeAfterReply(Client &client, const std::string &reason)
{
    sendReply(client.getFd(), "ERROR :" + reason);
    client.setClosing();
    client.getBuffer().clear();
}
