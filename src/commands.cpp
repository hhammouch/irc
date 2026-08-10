#include "../includes/server.hpp"



void Server::cmdPass(Client& client, const std::string& params) {
	// Already registered? Can't send PASS again
	if (client.isRegistered()) {
		sendReply(client.getFd(),
			":ircserv 462 " + client.getNickname()
			+ " :You may not reregister\r\n");
		return;
	}

	// No password provided?
	if (params.empty()) {
		sendReply(client.getFd(),
			":ircserv 461 * PASS :Not enough parameters\r\n");
		return;
	}

	// Check if password matches
	if (params == _password) {
		client.setPassCorrect(true);
	} else {
		sendReply(client.getFd(),
			":ircserv 464 * :Password incorrect\r\n");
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
