#include "../includes/server.hpp"



void Server::cmdPass(Client& client, const std::vector<std::string>& params) {
	if (client.isRegistered()) {
		sendReply(client.getFd(), ":ircserv 462 " + client.getNickname() + " :You may not reregister\r\n");
		return;
	}

	if (params.empty()) {
		sendReply(client.getFd(), ":ircserv 461 * PASS :Not enough parameters\r\n");
		return;
	}

	if (params[0] == _password) {
		client.setPassCorrect(true);
	} else {
		sendReply(client.getFd(), ":ircserv 464 * :Password incorrect\r\n");
		removeClient(client.getFd(), "Password incorrect");
	}
}

void Server::cmdNick(Client& client, const std::vector<std::string>& params_vec)
{
	if (!client.isPassCorrect()) {
		sendReply(client.getFd(), ":ircserv 464 * :Password incorrect\r\n");
		removeClient(client.getFd(), "Password incorrect");
		return;
	}

	if (params_vec.empty()) {
		sendReply(client.getFd(), ":ircserv 431 * :No nickname given\r\n");
		return;
	}
	std::string nick = params_vec[0];
	
	// Valid chars check
	if (nick.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_\\|[]{}^") != std::string::npos) {
		sendReply(client.getFd(), ":ircserv 432 * " + nick + " :Erroneus nickname\r\n");
		return;
	}
	// First char must not be a digit (RFC 1459)
	if (nick[0] >= '0' && nick[0] <= '9') {
		sendReply(client.getFd(), ":ircserv 432 * " + nick + " :Erroneus nickname\r\n");
		return;
	}

	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it) {
		if (it->second.getNickname() == nick && it->second.getFd() != client.getFd()) {
			sendReply(client.getFd(), ":ircserv 433 * " + nick + " :Nickname is already in use\r\n");
			return;
		}
	}

	std::string oldPrefix = client.getPrefix();
	client.setNickname(nick);

	if (client.isRegistered()) {
		std::string msg = oldPrefix + " NICK :" + nick + "\r\n";
		sendReply(client.getFd(), msg);
		const std::vector<std::string> &chans = client.getChannels();
		for (size_t i = 0; i < chans.size(); i++) {
			std::map<std::string, Channel>::iterator ch = _channels.find(chans[i]);
			if (ch != _channels.end())
				sendToChannel(ch->second, msg, client.getFd());
		}
	} else if (!client.getUsername().empty() && !client.getRealname().empty()) {
		client.setRegistered(true);
		sendReply(client.getFd(), ":ircserv 001 " + client.getNickname() + " :Welcome to the IRC server\r\n");
	}
}

void Server::cmdUser(Client& client, const std::vector<std::string>& params_vec)
{
	if (!client.isPassCorrect()) {
		sendReply(client.getFd(), ":ircserv 464 * :Password incorrect\r\n");
		removeClient(client.getFd(), "Password incorrect");
		return;
	}

	if (client.isRegistered()) {
		sendReply(client.getFd(), ":ircserv 462 " + client.getNickname() + " :You may not reregister\r\n");
		return;
	}

	if (params_vec.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname() + " USER :Not enough parameters\r\n");
		return;
	}

	std::string params = params_vec[0];
	std::size_t first = params.find(' ');
	if (first == std::string::npos) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname() + " USER :Not enough parameters\r\n");
		return;
	}
	std::size_t second = params.find(' ', first + 1);
	if (second == std::string::npos) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname() + " USER :Not enough parameters\r\n");
		return;
	}
	std::size_t third = params.find(' ', second + 1);

	if (third == std::string::npos || third + 1 >= params.size() || params[third + 1] != ':') {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname() + " USER :Not enough parameters\r\n");
		return;
	}

	std::string username = params.substr(0, first);
	std::string realname = params.substr(third + 2);

	if (username.empty() || realname.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname() + " USER :Not enough parameters\r\n");
		return;
	}

	client.setUsername(username);
	client.setRealname(realname);

	if (!client.getNickname().empty() && !client.isRegistered()) {
		client.setRegistered(true);
		sendReply(client.getFd(), ":ircserv 001 " + client.getNickname() + " :Welcome to the IRC server\r\n");
	}
}
