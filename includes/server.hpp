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
# include <cerrno>
# include <map>
#include "../includes/channel.hpp"
#include "../includes/parser.hpp"

extern bool g_running;

class Server
{
    private:
        int								_port;
        std::string						_password;
        int								_serverFd;
        std::vector<struct pollfd>		_pollfds;
		std::map<int, Client>			_clients;
		std::map<std::string, Channel> _channels;
		Parser							_parser;
    public:
        Server(int port, const std::string &password);
        ~Server();
        void cleanup();
        void runServer();
        void socketSetup();
		void acceptClient();
		void receiveData(int fd);
		void sendData(int fd);
		void removeClient(int fd, const std::string& reason = "Connection closed");
		void processLine(Client &client, const std::string &line);

		void sendReply(int fd, const std::string &msg);
		void sendToChannel(Channel &chan, const std::string &msg, int excludeFd);

		// look up a connected client by nickname, NULL if nobody has that nick
		Client *findClientByNick(const std::string &nick);

		void joinOne(Client& client, const std::string& name, const std::string& key);
		void privmsgOne(Client& client, const std::string& target, const std::string& text);

		void cmdPass(Client& client, const std::vector<std::string>& params);
		void cmdNick(Client& client, const std::vector<std::string>& params);
		void cmdUser(Client& client, const std::vector<std::string>& params);
		void cmdJoin(Client& client, const std::vector<std::string>& params);
		void cmdPart(Client& client, const std::vector<std::string>& params);
		void cmdPrivmsg(Client& client, const std::vector<std::string>& params);
		void cmdNotice(Client& client, const std::vector<std::string>& params);
		void cmdQuit(Client& client, const std::vector<std::string>& params);
		void cmdKick(Client& client, const std::vector<std::string>& params);
		void cmdInvite(Client& client, const std::vector<std::string>& params);
		void cmdTopic(Client& client, const std::vector<std::string>& params);
		void cmdMode(Client& client, const std::vector<std::string>& params);


};

#endif