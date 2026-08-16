#include "../includes/server.hpp"

Server::Server(int port, const std::string &password) : _port(port), _password(password), _serverFd(-1){}


void Server::cleanup(){
	std::cout << "server cleanup.\n";
	// out code (close fd etc)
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
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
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
				// !!!!!!!!!!!!!! remove client !!!!!!!!!!!!!!
				i--;
				continue;
			}
			if(_pollfds[i].revents & POLLIN)
			{
				if (_pollfds[i].fd == _serverFd)
					acceptClient();
				else
					receiveData(_pollfds[i].fd);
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
	/*
	 * MODIFIED:
	 * Replaced the old manual message extraction with
	 * Parser::extractMessages().
	 *
	 * The parser now handles finding complete IRC messages
	 * in the client's buffer and removing them from the buffer.
	 */

	// // std::string &buffer = client.getBuffer();
	// // size_t pos;
	// // while ((pos = buffer.find('\n')) != std::string::npos) {

	// // 	std::string line = buffer.substr(0, pos);
	// // 	buffer = buffer.substr(pos + 1);
	// // 	if (!line.empty() && line[line.size() - 1] == '\r')
	// // 		line.resize(line.size() - 1);
	// // 	if (line.empty())
	// // 		continue;

	// // 	processLine(client, line);

	// // 	//Check if client still exists
	// // 	it = _clients.find(fd);
	// // 	if (it == _clients.end())
	// // 		return;
	// // }
	// 

	std::string &buffer = client.getBuffer();

	std::vector<std::string> messages = _parser.extractMessages(buffer);

	for (size_t i = 0; i < messages.size(); i++)
	{
		if (messages[i].empty())
			continue;

		processLine(client, messages[i]);
	}

}

void Server::removeClient(int fd){
	std::map<int, Client>::iterator it = _clients.find(fd);
	if (it == _clients.end())
		return;

	Client &client = it->second;
	std::cout << "Client disconnected: fd=" << fd;
	if (!client.getNickname().empty())
		std::cout << " nick=" << client.getNickname();
	std::cout << std::endl;

	const std::vector<std::string> &chans = client.getChannels();
	for (size_t i = 0; i < chans.size(); i++){
		std::map<std::string, Channel>::iterator ch = _channels.find(chans[i]);
		if (ch != _channels.end()){
			std::string quitMsg = client.getPrefix() + " QUIT :Connection closed\r\n";
			sendToChannel(ch->second, quitMsg, fd);
			ch->second.removeMember(fd);
			if (ch->second.isEmpty())
				_channels.erase(ch);
		}
	}
	// close socket
	close(fd);
	for (size_t i = 0; i < _pollfds.size(); i++){
		if (_pollfds[i].fd == fd){
			_pollfds.erase(_pollfds.begin() + i);
			break;
		}
	}
	_clients.erase(fd);
}

void Server::processLine(Client &client, const std::string &line) 
{
	/*
	 * MODIFIED:
	 * Removed the old manual command/parameter parsing here.
	 * Parser::parse() now handles the parsing and returns a ParsedCmd.
	 *
	 * processLine() now only uses the parsed command and parameters
	 * to route the request to the correct handler.
	 */

// 	// std::cout << "[" << client.getNickname() << "] " << line << std::endl;

// 	// std::string command, params;
// 	// size_t spacePos = line.find(' ');
// 	// if (spacePos != std::string::npos){
// 	// 	command = line.substr(0, spacePos);
// 	// 	params = line.substr(spacePos + 1);
// 	// }
// 	// else
// 	// 	command = line;
// 	// for (size_t i = 0; i < command.size(); i++)
// 	// 	command[i] = std::toupper(command[i]);
	/*
	 * OLD CODE:
	 * Manual parsing was done directly in processLine().
	 *
	 * REPLACED:
	 * This responsibility was moved to Parser::parse()
	 * to keep parsing in one place and avoid duplicate parsing logic.
	 */
	ParsedCmd cmd = _parser.parse(line);

	std::string command = cmd.getName();
	const std::vector<std::string>& params = cmd.getParams();

	// --- STEP 1: REGISTRATION (Must be accessible before registration) ---
	if (command == "CAP") { // Ignore CAP (sent by modern clients)
		return;
	}
	if (command == "PASS")
	{
		cmdPass(client, params.empty() ? "" : params[0]);
		return;
	}

	if (command == "NICK")
	{
		cmdNick(client, params.empty() ? "" : params[0]);
		return;
	}

	if (command == "USER")
	{
		cmdUser(client, params.empty() ? "" : params[0]);
		return;
	}

	// --- STEP 2: KEEP-ALIVE & DISCONNECT (Accessible anytime) ---
	if (command == "QUIT") {
		//cmdQuit(client, params);
		return;
	}
	if (command == "PING") {
		//sendReply(client.getFd(), ":ircserv PONG ircserv :" + params + "\r\n");
		return;
	}

	// SECURITY CHECK: ALL COMMANDS BELOW REQUIRE REGISTRATION

	if (!client.isRegistered()) {
		sendReply(client.getFd(), ":ircserv 451 * :You have not registered\r\n");
		return;
	}

	// --- STEP 3: DIRECT MESSAGING ---
	if (command == "PRIVMSG") {
		//cmdPrivmsg(client, params);
		return;
	}
	if (command == "NOTICE") {
		//cmdNotice(client, params);
		return;
	}

	// --- STEP 4: CHANNEL BASICS ---
	if (command == "JOIN") 
	{
		// cmdJoin(client, params);
		// return;
		if (!params.empty())
			cmdJoin(client, params[0]);
		else
			cmdJoin(client, "");
		return;
	}
	if (command == "PART") {
		//cmdPart(client, params);
		return;
	}

	// --- STEP 5 & 6: CHANNEL MODERATION ---
	if (command == "TOPIC") {
		//cmdTopic(client, params);
		return;
	}
	if (command == "KICK") {
		//cmdKick(client, params);
		return;
	}
	if (command == "INVITE") {
		//cmdInvite(client, params);
		return;
	}

	// --- STEP 7: THE FINAL BOSS ---
	if (command == "MODE") {
		//cmdMode(client, params);
		return;
	}
	sendReply(client.getFd(), ":ircserv 421 " + client.getNickname() 
		+ " " + command + " :Unknown command\r\n");
}

void Server::sendReply(int fd, const std::string &msg) {
	if (send(fd, msg.c_str(), msg.size(), 0) < 0)
		std::cerr << "send() failed to fd=" << fd << std::endl;
}

void Server::sendToChannel(Channel &chan, const std::string &msg, int excludeFd) {
	const std::map<int, Client*> &members = chan.getMembers();
	for (std::map<int, Client*>::const_iterator it = members.begin();
		 it != members.end(); ++it) {
		if (it->first != excludeFd)
			sendReply(it->first, msg);
	}
}

