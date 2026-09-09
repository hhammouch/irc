#include "../includes/server.hpp"
#include "../includes/utils.hpp"

void Server::cmdJoin(Client &client, const std::vector<std::string> &params)
{
	std::string names = params.size() > 0 ? params[0] : "";
	std::string keys  = params.size() > 1 ? params[1] : "";

	if (names.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " JOIN :Not enough parameters\r\n");
		return;
	}

	std::vector<std::string> nameList = splitComma(names);
	std::vector<std::string> keyList  = keys.empty() ? std::vector<std::string>() : splitComma(keys);

	for (size_t i = 0; i < nameList.size(); ++i) {
		std::string key = i < keyList.size() ? keyList[i] : "";
		joinOne(client, nameList[i], key);
	}
}

void Server::joinOne(Client &client, const std::string &name, const std::string &key)
{
	if (!isValidChannelName(name)) {
		sendReply(client.getFd(), ":ircserv 403 " + client.getNickname()
			+ " " + name + " :No such channel\r\n");
		return;
	}

	std::map<std::string, Channel>::iterator it = _channels.find(name);

	if (it == _channels.end()) {
		_channels.insert(std::make_pair(name, Channel(name)));
		it = _channels.find(name);
		it->second.addMember(&client);
		it->second.addOperator(&client);
	}
	else {
		Channel &chan = it->second;
		if (chan.hasMember(client.getFd()))
			return;

		if (!chan.getKey().empty() && key != chan.getKey()) {
			sendReply(client.getFd(), ":ircserv 475 " + client.getNickname()
				+ " " + name + " :Cannot join channel (+k)\r\n");
			return;
		}
		if (chan.getUserLimit() > 0
			&& (int)chan.getMemberCount() >= chan.getUserLimit()) {
			sendReply(client.getFd(), ":ircserv 471 " + client.getNickname()
				+ " " + name + " :Cannot join channel (+l)\r\n");
			return;
		}
		if (chan.isInviteOnly() && !chan.isInvited(client.getNickname())) {
			sendReply(client.getFd(), ":ircserv 473 " + client.getNickname()
				+ " " + name + " :Cannot join channel (+i)\r\n");
			return;
		}
		chan.addMember(&client);
	}

	Channel &chan = it->second;
	client.addChannel(name);

	chan.broadcast(client.getPrefix() + " JOIN " + name + "\r\n", -1);

	if (chan.getTopic().empty())
		sendReply(client.getFd(), ":ircserv 331 " + client.getNickname()
			+ " " + name + " :No topic is set\r\n");
	else
		sendReply(client.getFd(), ":ircserv 332 " + client.getNickname()
			+ " " + name + " :" + chan.getTopic() + "\r\n");

	sendReply(client.getFd(), ":ircserv 353 " + client.getNickname()
		+ " = " + name + " :" + chan.getNickList() + "\r\n");
	sendReply(client.getFd(), ":ircserv 366 " + client.getNickname()
		+ " " + name + " :End of /NAMES list\r\n");
}

void Server::cmdPart(Client &client, const std::vector<std::string> &params)
{
	std::string name = params.size() > 0 ? params[0] : "";

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " PART :Not enough parameters\r\n");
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

	std::string reason = params.size() > 1 ? params[1] : "";
	std::string msg = client.getPrefix() + " PART " + name;
	if (!reason.empty())
		msg += " :" + reason;
	msg += "\r\n";

	chan.broadcast(msg, -1);

	chan.removeMember(client.getFd());
	client.removeChannel(name);

	if (chan.isEmpty())
		_channels.erase(it);
}
