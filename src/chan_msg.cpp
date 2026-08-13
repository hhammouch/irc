#include "../includes/server.hpp"
#include "../includes/utils.hpp"

void Server::cmdPrivmsg(Client &client, const std::string &params)
{
	std::string rest = params;
	std::string target = nextToken(rest);

	if (target.empty()) {
		sendReply(client.getFd(), ":ircserv 411 " + client.getNickname()
			+ " :No recipient given (PRIVMSG)\r\n");
		return;
	}
	std::string text = getTrailing(rest);
	if (text.empty()) {
		sendReply(client.getFd(), ":ircserv 412 " + client.getNickname()
			+ " :No text to send\r\n");
		return;
	}

	std::string msg = client.getPrefix() + " PRIVMSG " + target + " :" + text + "\r\n";

	if (isValidChannelName(target)) {
		std::map<std::string, Channel>::iterator it = _channels.find(target);
		if (it == _channels.end()) {
			sendReply(client.getFd(), ":ircserv 403 " + client.getNickname()
				+ " " + target + " :No such channel\r\n");
			return;
		}
		if (!it->second.hasMember(client.getFd())) {
			sendReply(client.getFd(), ":ircserv 404 " + client.getNickname()
				+ " " + target + " :Cannot send to channel\r\n");
			return;
		}
		it->second.broadcast(msg, client.getFd());
	}
	else {
		Client *dest = findClientByNick(target);
		if (!dest) {
			sendReply(client.getFd(), ":ircserv 401 " + client.getNickname()
				+ " " + target + " :No such nick/channel\r\n");
			return;
		}
		sendReply(dest->getFd(), msg);
	}
}

void Server::cmdTopic(Client &client, const std::string &params)
{
	std::string rest = params;
	std::string name = nextToken(rest);

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " TOPIC :Not enough parameters\r\n");
		return;
	}
	std::map<std::string, Channel>::iterator it = _channels.find(name);
	if (it == _channels.end()) {
		sendReply(client.getFd(), ":ircserv 403 " + client.getNickname()
			+ " " + name + " :No such channel\r\n");
		return;
	}
	Channel &chan = it->second;
	if (!chan.hasMember(client.getFd())) {
		sendReply(client.getFd(), ":ircserv 442 " + client.getNickname()
			+ " " + name + " :You're not on that channel\r\n");
		return;
	}

	if (rest.find_first_not_of(' ') == std::string::npos) {
		if (chan.getTopic().empty())
			sendReply(client.getFd(), ":ircserv 331 " + client.getNickname()
				+ " " + name + " :No topic is set\r\n");
		else
			sendReply(client.getFd(), ":ircserv 332 " + client.getNickname()
				+ " " + name + " :" + chan.getTopic() + "\r\n");
		return;
	}

	if (chan.isTopicRestricted() && !chan.isOperator(client.getFd())) {
		sendReply(client.getFd(), ":ircserv 482 " + client.getNickname()
			+ " " + name + " :You're not channel operator\r\n");
		return;
	}

	std::string topic = getTrailing(rest);
	chan.setTopic(topic);
	chan.broadcast(client.getPrefix() + " TOPIC " + name + " :" + topic + "\r\n", -1);
}
