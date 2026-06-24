#ifndef SERVER_HPP
#define SERVER_HPP

# include <iostream>
# include <cstdlib>
# include <string>
# include <sys/socket.h>
# include <netinet/in.h>
# include <poll.h>
# include <unistd.h>
# include <vector>
# include <fcntl.h>
# include <cstring> 
# include <csignal> 
# include <arpa/inet.h> 

extern bool g_running;

class Server
{
    private:
        int								_port;
        std::string						_password;
        int								_serverFd;
        std::vector<struct pollfd>		_pollfds;
    public:
        Server(int port, const std::string &password);
        ~Server();
        void cleanup();
        void runServer();
        void socketSetup();
		void acceptClient();


};

#endif