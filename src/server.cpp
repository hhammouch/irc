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
    
    struct pollfd   pfd;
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
    while (true)
    {
        //network poll code 
    }
}
