#include "../includes/server.hpp"
#include "../includes/utils.hpp"

void Server::cmdKick(Client &client, const std::vector<std::string> &params)
{
	std::string name   = params.size() > 0 ? params[0] : "";
	std::string target = params.size() > 1 ? params[1] : "";

	if (name.empty() || target.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " KICK :Not enough parameters\r\n");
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
	if (!chan.isOperator(client.getFd())) {
		sendReply(client.getFd(), ":ircserv 482 " + client.getNickname()
			+ " " + name + " :You're not channel operator\r\n");
		return;
	}

	Client *victim = findClientByNick(target);
	if (!victim || !chan.hasMember(victim->getFd())) {
		sendReply(client.getFd(), ":ircserv 441 " + client.getNickname()
			+ " " + target + " " + name + " :They aren't on that channel\r\n");
		return;
	}

	std::string reason = params.size() > 2 ? params[2] : "";
	if (reason.empty())
		reason = client.getNickname();

	chan.broadcast(client.getPrefix() + " KICK " + name + " " + target
		+ " :" + reason + "\r\n", -1);

	chan.removeMember(victim->getFd());
	victim->removeChannel(name);

	if (chan.isEmpty())
		_channels.erase(it);
}

void Server::cmdInvite(Client &client, const std::vector<std::string> &params)
{
	std::string target = params.size() > 0 ? params[0] : "";
	std::string name   = params.size() > 1 ? params[1] : "";

	if (target.empty() || name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " INVITE :Not enough parameters\r\n");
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
	if (chan.isInviteOnly() && !chan.isOperator(client.getFd())) {
		sendReply(client.getFd(), ":ircserv 482 " + client.getNickname()
			+ " " + name + " :You're not channel operator\r\n");
		return;
	}

	Client *guest = findClientByNick(target);
	if (!guest) {
		sendReply(client.getFd(), ":ircserv 401 " + client.getNickname()
			+ " " + target + " :No such nick/channel\r\n");
		return;
	}
	if (chan.hasMember(guest->getFd())) {
		sendReply(client.getFd(), ":ircserv 443 " + client.getNickname()
			+ " " + target + " " + name + " :is already on channel\r\n");
		return;
	}

	chan.addInvite(target);

	sendReply(client.getFd(), ":ircserv 341 " + client.getNickname()
		+ " " + target + " " + name + "\r\n");
	sendReply(guest->getFd(), client.getPrefix() + " INVITE " + target
		+ " :" + name + "\r\n");
}
