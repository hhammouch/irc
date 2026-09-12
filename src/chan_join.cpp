#include "../includes/server.hpp"
#include "../includes/utils.hpp"

void Server::cmdJoin(Client &client, const std::vector<std::string> &params)
{

	if (!params.empty() && params[0] == "0") {
		std::vector<std::string> channels = client.getChannels();
		for (size_t i = 0; i < channels.size(); ++i)
			cmdPart(client, std::vector<std::string>(1, channels[i]));
		return;
	}
	if (!params.empty() && params[0].find(',') != std::string::npos) {
		std::vector<std::string> names = splitComma(params[0]);
		std::vector<std::string> keys = splitComma(params.size() > 1 ? params[1] : "");
		if (names.size() > Limits::targets) {
			numeric(client, "407", "* :Too many targets");
			return;
		}
		std::set<std::string> handled;
		for (size_t i = 0; i < names.size(); ++i) {
			if (!handled.insert(ircLower(names[i])).second) continue;
			std::vector<std::string> single(1, names[i]);
			single.push_back(i < keys.size() ? keys[i] : "");
			cmdJoin(client, single);
		}
		return;
	}
	std::string name = params.size() > 0 ? params[0] : "";
	std::string key  = params.size() > 1 ? params[1] : "";

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " JOIN :Not enough parameters\r\n");
		return;
	}
	if (!isValidChannelName(name)) {
		sendReply(client.getFd(), ":ircserv 403 " + client.getNickname()
			+ " " + name + " :No such channel\r\n");
		return;
	}

	std::map<std::string, Channel>::iterator it = _channels.find(ircLower(name));

	if (client.isInChannel(name)) return;
	if (client.getChannels().size() >= Limits::channelsPerClient) {
		numeric(client, "405", name + " :You have joined too many channels");
		return;
	}
	if (it == _channels.end()) {
		if (_channels.size() >= Limits::channels) {
			numeric(client, "405", name + " :Too many channels on server");
			return;
		}
		_channels.insert(std::make_pair(ircLower(name), Channel(name)));
		it = _channels.find(ircLower(name));
		it->second.addMember(&client);
		it->second.addOperator(&client);
	}
	else {
		Channel &chan = it->second;
		name = chan.getName();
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
		if (chan.isInviteOnly() && !chan.isInvited(client.getFd())) {
			sendReply(client.getFd(), ":ircserv 473 " + client.getNickname()
				+ " " + name + " :Cannot join channel (+i)\r\n");
			return;
		}
		chan.addMember(&client);
	}

	Channel &chan = it->second;
	name = chan.getName();
	client.addChannel(name);
	chan.removeInvite(client.getFd());

	chan.broadcast(client.getPrefix() + " JOIN " + name + "\r\n", -1);

	if (chan.getTopic().empty())
		sendReply(client.getFd(), ":ircserv 331 " + client.getNickname()
			+ " " + name + " :No topic is set\r\n");
	else
		sendReply(client.getFd(), ":ircserv 332 " + client.getNickname()
			+ " " + name + " :" + chan.getTopic() + "\r\n");

	sendNames(client, chan);
}

void Server::cmdPart(Client &client, const std::vector<std::string> &params)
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
			cmdPart(client, single);
		}
		return;
	}
	std::string name = params.size() > 0 ? params[0] : "";

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " PART :Not enough parameters\r\n");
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
