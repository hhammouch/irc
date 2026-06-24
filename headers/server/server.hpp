#ifndef SERVER_HPP
#define SERVER_HPP

# include <iostream>
# include <cstdlib>
# include <string>


class Server
{
    private:
        int                 _port;
        std::string         _password;
    public:
        Server(int port, const std::string &password);
        ~Server();
        void cleanup();
        void start();


};

#endif