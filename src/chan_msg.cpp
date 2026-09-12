#include "../includes/server.hpp"
#include "../includes/utils.hpp"

void Server::cmdPrivmsg(Client &client, const std::vector<std::string> &params)
{

	if (params.size() > 0 && params[0].find(',') != std::string::npos) {
		std::vector<std::string> targets = splitComma(params[0]);
		if (targets.size() > Limits::targets) {
			numeric(client, "407", "* :Too many targets");
			return;
		}
		std::set<std::string> handled;
		for (size_t i = 0; i < targets.size(); ++i) {
			if (!handled.insert(ircLower(targets[i])).second) continue;
			std::vector<std::string> single = params;
			single[0] = targets[i];
			cmdPrivmsg(client, single);
		}
		return;
	}
	std::string target = params.size() > 0 ? params[0] : "";

	if (target.empty()) {
		sendReply(client.getFd(), ":ircserv 411 " + client.getNickname()
			+ " :No recipient given (PRIVMSG)\r\n");
		return;
	}
	std::string text = params.size() > 1 ? params[1] : "";
	if (text.empty()) {
		sendReply(client.getFd(), ":ircserv 412 " + client.getNickname()
			+ " :No text to send\r\n");
		return;
	}

	std::string msg = client.getPrefix() + " PRIVMSG " + target + " :" + text + "\r\n";

	if (isValidChannelName(target)) {
		std::map<std::string, Channel>::iterator it = _channels.find(ircLower(target));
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
		msg = client.getPrefix() + " PRIVMSG " + it->second.getName() + " :" + text + "\r\n";
		it->second.broadcast(msg, client.getFd());
	}
	else {
		Client *dest = findClientByNick(target);
		if (!dest) {
			sendReply(client.getFd(), ":ircserv 401 " + client.getNickname()
				+ " " + target + " :No such nick/channel\r\n");
			return;
		}
		msg = client.getPrefix() + " PRIVMSG " + dest->getNickname() + " :" + text + "\r\n";
		sendReply(dest->getFd(), msg);
	}
}

void Server::cmdTopic(Client &client, const std::vector<std::string> &params)
{
	std::string name = params.size() > 0 ? params[0] : "";

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " TOPIC :Not enough parameters\r\n");
		return;
	}
	std::map<std::string, Channel>::iterator it = _channels.find(ircLower(name));
	if (it == _channels.end()) {
		sendReply(client.getFd(), ":ircserv 403 " + client.getNickname()
			+ " " + name + " :No such channel\r\n");
		return;
	}
	Channel &chan = it->second;
	name = chan.getName();
	if (!chan.hasMember(client.getFd())) {
		sendReply(client.getFd(), ":ircserv 442 " + client.getNickname()
			+ " " + name + " :You're not on that channel\r\n");
		return;
	}

	if (params.size() < 2) {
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

	std::string topic = params[1].substr(0, Limits::topic);
	chan.setTopic(topic);
	chan.broadcast(client.getPrefix() + " TOPIC " + name + " :" + topic + "\r\n", -1);
}

// NOTICE: like PRIVMSG but silently ignores errors (no error replies sent back)
void Server::cmdNotice(Client &client, const std::vector<std::string> &params)
{

	if (params.size() > 0 && params[0].find(',') != std::string::npos) {
		std::vector<std::string> targets = splitComma(params[0]);
		if (targets.size() > Limits::targets) {
			return;
		}
		std::set<std::string> handled;
		for (size_t i = 0; i < targets.size(); ++i) {
			if (!handled.insert(ircLower(targets[i])).second) continue;
			std::vector<std::string> single = params;
			single[0] = targets[i];
			cmdNotice(client, single);
		}
		return;
	}
	std::string target = params.size() > 0 ? params[0] : "";
	if (target.empty())
		return;
	std::string text = params.size() > 1 ? params[1] : "";
	if (text.empty())
		return;

	std::string msg = client.getPrefix() + " NOTICE " + target + " :" + text + "\r\n";

	if (isValidChannelName(target)) {
		std::map<std::string, Channel>::iterator it = _channels.find(ircLower(target));
		if (it == _channels.end() || !it->second.hasMember(client.getFd()))
			return; // silently ignore
		msg = client.getPrefix() + " NOTICE " + it->second.getName() + " :" + text + "\r\n";
		it->second.broadcast(msg, client.getFd());
	} else {
		Client *dest = findClientByNick(target);
		if (!dest)
			return; // silently ignore
		msg = client.getPrefix() + " NOTICE " + dest->getNickname() + " :" + text + "\r\n";
		sendReply(dest->getFd(), msg);
	}
}

