#include "../../headers/server/server.hpp"

Server::Server(int port, const std::string &password) : _port(port), _password(password){}


void Server::cleanup(){
    std::cout << "Server cleanup done.\n";
    // out code (close fd etc)
}

Server::~Server() {
    cleanup();
}

void Server::start()
{
    while (true)
    {
        //network poll code 
    }
}
