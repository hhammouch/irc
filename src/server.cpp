#include "../includes/server.hpp"

Server::Server(int port, const std::string &password) : _port(port), _password(password), _serverFd(-1){}


void Server::cleanup(){
	std::cout << "server cleanup.\n";
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		close(it->first);
	_clients.clear();
	_pollfds.clear();
	if (_serverFd >= 0) {
		close(_serverFd);
		_serverFd = -1;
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
		throw std::runtime_error("sokcet() failed");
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
		for (size_t i = 0; i < _pollfds.size(); i++) {
			if (_pollfds[i].fd == _serverFd) continue;
			std::map<int, Client>::iterator it = _clients.find(_pollfds[i].fd);
			if (it != _clients.end() && !it->second.getOutBuffer().empty())
				_pollfds[i].events = POLLIN | POLLOUT;
			else
				_pollfds[i].events = POLLIN;
		}

		int	ret = poll(&_pollfds[0], _pollfds.size(), -1);
		if (ret < 0)
		{
			if (!g_running)
				break;
			throw std::runtime_error("poll() failed");
		}
		// check sockets for events
		for (size_t i = 0; i < _pollfds.size(); i++)
		{
			if (_pollfds[i].revents == 0)
				continue;
			if (_pollfds[i].revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				if (_pollfds[i].fd == _serverFd)
					throw std::runtime_error("Server socket error");
				removeClient(_pollfds[i].fd, "Connection closed");
				i--;
				continue;
			}
			int fd = _pollfds[i].fd;
			size_t sizeBefore = _pollfds.size();
			if(_pollfds[i].revents & POLLIN)
			{
				if (fd == _serverFd)
					acceptClient();
				else
					receiveData(fd);
			}
			// receiveData() may have called removeClient(), which erases from
			// _pollfds and shifts every later element left by one — index i now
			// refers to a different (or nonexistent) entry, so resync instead of
			// reading stale revents/fd below.
			if (_pollfds.size() < sizeBefore)
			{
				i--;
				continue;
			}
			if(_pollfds[i].revents & POLLOUT)
			{
				sendData(fd);
			}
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
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			return ;
		std::cerr << "accept() failed" << std::endl;
		return ;
	}

	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0) {
		std::cerr << "fcntl() failed on client socket" << std::endl;
		close(clientFd);
		return;
	}
	
	char	ipStr[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &clientAddr.sin_addr, ipStr, INET_ADDRSTRLEN);

	Client newClient(clientFd);
	newClient.setHostname(std::string(ipStr));
	_clients.insert(std::make_pair(clientFd, newClient));

	struct pollfd	pfd;
	pfd.fd = clientFd;
	pfd.events = POLLIN; // watch for incoming data
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	std::cout << "New client connected: fd= " << clientFd << " ip= " << ipStr << std::endl;
}

void Server::receiveData(int fd)
{
	char buf[512]; // max of irc messages is 512 bytes
	int bytes = recv(fd, buf, sizeof(buf) - 1, 0);

	if (bytes <= 0){
		removeClient(fd);
		return;
	}
	buf[bytes] = '\0';
	//find this client
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it == _clients.end())
		return;
	Client &client = it->second;

	client.appendBuffer(std::string(buf, bytes));

	// prevent huge buffers
	if (client.getBuffer().size() > 8192){
		removeClient(fd);
		return;
	}
	
	std::string &buffer = client.getBuffer();
	std::vector<std::string> messages = _parser.extractMessages(buffer);

	for (size_t i = 0; i < messages.size(); i++)
	{
		if (messages[i].empty())
			continue;

		processLine(client, messages[i]);

		//Check if client still exists
		it = _clients.find(fd);
		if (it == _clients.end())
			return;
	}
}

void Server::removeClient(int fd, const std::string& reason)
{
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it != _clients.end())
	{
		Client &client = it->second;

		const std::vector<std::string> &chans = client.getChannels();
		for (size_t i = 0; i < chans.size(); i++)
		{
			std::map<std::string, Channel>::iterator ch = _channels.find(chans[i]);
			if (ch != _channels.end())
			{
				std::string quitMsg = client.getPrefix() + " QUIT :" + reason + "\r\n";
				sendToChannel(ch->second, quitMsg, fd);
				ch->second.removeMember(fd);
				if (ch->second.isEmpty())
					_channels.erase(ch);
			}
		}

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

	if (command == "CAP") { // Ignore CAP (sent by modern clients)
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
	if (command == "PING") {
		sendReply(client.getFd(), ":ircserv PONG ircserv :" + (params.empty() ? "" : params[0]) + "\r\n");
		return;
	}

	// ALL COMMANDS BELOW REQUIRE REGISTRATION
	if (!client.isRegistered()) {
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

	int bytes = send(fd, buffer.c_str(), buffer.size(), 0);
	if (bytes < 0) {
		std::cerr << "send() failed to fd=" << fd << std::endl;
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

