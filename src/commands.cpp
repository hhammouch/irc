#include "../includes/server.hpp"
#include <sstream>



void Server::cmdPass(Client& client, const std::string& params) 
{
	// Already registered? Can't send PASS again
	if (client.isRegistered()) 
	{
		sendReply(client.getFd(),
			":ircserv 462 " + client.getNickname() + " :You may not reregister\r\n");
		return;
	}

	// No password provided?
	if (params.empty()) 
	{
		sendReply(client.getFd(), ":ircserv 461 * PASS :Not enough parameters\r\n");
		return;
	}

	
	// Check if password matches
	if (params != _password) 
	{
		sendReply(client.getFd(), ":ircserv 464 * :Password incorrect\r\n");
		return;
	}

	client.setPassCorrect(true);
}

void Server::cmdNick(Client& client, const std::string& params)
{
        // NICK requires a nickname.
        // If no nickname was provided, return ERR_NONICKNAMEGIVEN (431).
        if (params.empty())
        {
                sendReply(client.getFd(),
                        ":ircserv 431 * :No nickname given\r\n");
                return;
        }

        // Check every connected client to make sure that the requested
        // nickname is not already being used by another client.
        for (std::map<int, Client>::iterator it = _clients.begin();
                it != _clients.end(); ++it)
        {
                // Same nickname + different file descriptor = another client.
                if (it->second.getNickname() == params
                        && it->second.getFd() != client.getFd())
                {
                        // ERR_NICKNAMEINUSE (433)
                        sendReply(client.getFd(),
                                ":ircserv 433 * " + params
                                + " :Nickname is already in use\r\n");
                        return;
                }
        }

        // The nickname is valid and available,
        // so store it in the Client object.
        client.setNickname(params);

        // A client becomes registered only when all required information
        // has been received:
        //   1. Correct password
        //   2. NICK
        //   3. USER / username
        //   4. REALNAME
        //
        // This check allows registration to finish regardless of whether
        // NICK or USER was received first.
        if (client.isPassCorrect()
                && !client.getUsername().empty()
                && !client.getRealname().empty()
                && !client.isRegistered())
        {
                client.setRegistered(true);

                // RPL_WELCOME (001)
                sendReply(client.getFd(),
                        ":ircserv 001 " + client.getNickname()
                        + " :Welcome to the IRC server\r\n");
        }
}

void Server::cmdUser(Client& client, const std::string& params)
{
	if (client.isRegistered())
	{
		sendReply(client.getFd(),
			":ircserv 462 " + client.getNickname()
			+ " :You may not reregister\r\n");
		return;
	}

	if (params.empty())
	{
		sendReply(client.getFd(),
			":ircserv 461 " + client.getNickname()
			+ " USER :Not enough parameters\r\n");
		return;
	}

	std::size_t first = params.find(' ');
	std::size_t second = params.find(' ', first + 1);
	std::size_t third = params.find(' ', second + 1);

	if (first == std::string::npos
		|| second == std::string::npos
		|| third == std::string::npos
		|| third + 1 >= params.size()
		|| params[third + 1] != ':')
	{
		sendReply(client.getFd(),
			":ircserv 461 " + client.getNickname()
			+ " USER :Not enough parameters\r\n");
		return;
	}

	std::string username = params.substr(0, first);
	std::string realname = params.substr(third + 2);

	if (username.empty() || realname.empty())
	{
		sendReply(client.getFd(),
			":ircserv 461 " + client.getNickname()
			+ " USER :Not enough parameters\r\n");
		return;
	}

	client.setUsername(username);
	client.setRealname(realname);

	if (client.isPassCorrect()
		&& !client.getNickname().empty()
		&& !client.isRegistered())
	{
		client.setRegistered(true);

		sendReply(client.getFd(),
			":ircserv 001 " + client.getNickname()
			+ " :Welcome to the IRC server\r\n");
	}
}

void Server::cmdJoin(Client& client, const std::string& params) {
	if (params.empty()) {
		sendReply(client.getFd(),
			":ircserv 461 " + client.getNickname()
			+ " JOIN :Not enough parameters\r\n");
		return;
	}
}


