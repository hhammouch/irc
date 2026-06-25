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
					return ; // receive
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

	std::cout << "New client connected: fd=" << clientFd << " ip=" << ipStr << std::endl;
	
}