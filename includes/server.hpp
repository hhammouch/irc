#ifndef SERVER_HPP
#define SERVER_HPP

# include <iostream>
# include "client.hpp"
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
# include <map>

extern bool g_running;

class Server
{
    private:
        int								_port;
        std::string						_password;
        int								_serverFd;
        std::vector<struct pollfd>		_pollfds;
		std::map<int, Client>			_clients;
    public:
        Server(int port, const std::string &password);
        ~Server();
        void cleanup();
        void runServer();
        void socketSetup();
		void acceptClient();

    void _cmdPass(Client& client, const std::string& params);
	void _cmdNick(Client& client, const std::string& params);
	void _cmdUser(Client& client, const std::string& params);
	void _cmdJoin(Client& client, const std::string& params);
	void _cmdPart(Client& client, const std::string& params);
	void _cmdPrivmsg(Client& client, const std::string& params);
	void _cmdNotice(Client& client, const std::string& params);
	void _cmdQuit(Client& client, const std::string& params);
	void _cmdKick(Client& client, const std::string& params);
	void _cmdInvite(Client& client, const std::string& params);
	void _cmdTopic(Client& client, const std::string& params);
	void _cmdMode(Client& client, const std::string& params);


};

#endif