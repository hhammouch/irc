#include "../includes/server.hpp"
#include "../includes/utils.hpp"

#include <climits>

// -k accepts an optional old key, but must not steal a later +o/+k/+l argument.
static size_t requiredArguments(const std::string &modes, size_t start, bool adding)
{
    size_t required = 0;
    for (size_t i = start; i < modes.size(); ++i) {
        if (modes[i] == '+') adding = true;
        else if (modes[i] == '-') adding = false;
        else if (modes[i] == 'o' || (adding && (modes[i] == 'k' || modes[i] == 'l'))) ++required;
    }
    return required;
}

void Server::cmdMode(Client &client, const std::vector<std::string> &params)
{
	std::string name = params.size() > 0 ? params[0] : "";

	if (name.empty()) {
		sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
			+ " MODE :Not enough parameters\r\n");
		return;
	}
	if (name[0] != '#' && name[0] != '&') {
		cmdUserMode(client, params);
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

	std::string modes = params.size() > 1 ? params[1] : "";
	size_t p_idx = 2;

	if (modes.empty()) {
		sendReply(client.getFd(), ":ircserv 324 " + client.getNickname()
			+ " " + name + " " + chan.getModeString(chan.hasMember(client.getFd())) + "\r\n");
		return;
	}

	// Irssi queries this list while opening channel settings.
	if (params.size() == 2 && (modes == "b" || modes == "+b")) {
		numeric(client, "368", name + " :End of channel ban list");
		return;
	}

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

	if (modes[0] != '+' && modes[0] != '-') {
		numeric(client, "472", modes.substr(0, 1) + " :Mode changes require + or -");
		return;
	}

	bool        adding      = true;
	std::string appliedMode = "";
	std::string appliedArgs = "";
	bool        anyChange   = false;

	for (size_t i = 0; i < modes.size(); i++)
	{
		char c = modes[i];

		if (c == '+' || c == '-') {
			adding = (c == '+');
			continue;
		}

		if (!chan.isOperator(client.getFd())) {
			numeric(client, "482", name + " :You're not channel operator");
			break;
		}
		appliedMode = adding ? "+" : "-";
		appliedArgs.clear();
		anyChange = false;

		if (c == 'i') {
			chan.setInviteOnly(adding);
			appliedMode += 'i';
			anyChange = true;
		}
		else if (c == 't') {
			chan.setTopicRestricted(adding);
			appliedMode += 't';
			anyChange = true;
		}
		else if (c == 'k') {
			if (adding) {
				std::string key = p_idx < params.size() ? params[p_idx++] : "";
				if (key.empty()) {
					sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
						+ " MODE :Not enough parameters\r\n");
					continue;
				}
				if (!isValidKey(key)) {
					numeric(client, "696", name + " k * :Invalid channel key");
					continue;
				}
				chan.setKey(key);
				appliedMode += 'k';
				appliedArgs += " " + key;
				anyChange = true;
			} else {
				if (params.size() - p_idx > requiredArguments(modes, i + 1, adding)) ++p_idx;
				appliedArgs = " *";
				chan.setKey("");
				appliedMode += 'k';
				anyChange = true;
			}
		}
		else if (c == 'l') {
			if (adding) {
				std::string arg = p_idx < params.size() ? params[p_idx++] : "";
				int limit = 0;
				if (arg.empty()) {
					sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
						+ " MODE :Not enough parameters\r\n");
					continue;
				}
				if (!parsePositiveInt(arg, INT_MAX, limit)) {
					numeric(client, "696", name + " l * :Invalid channel limit");
					continue;
				}
				chan.setUserLimit(limit);
				appliedMode += 'l';
				appliedArgs += " " + toStr(limit);
				anyChange = true;
			} else {
				chan.setUserLimit(0);
				appliedMode += 'l';
				anyChange = true;
			}
		}
		else if (c == 'o') {
			std::string nick = p_idx < params.size() ? params[p_idx++] : "";
			if (nick.empty()) {
				sendReply(client.getFd(), ":ircserv 461 " + client.getNickname()
					+ " MODE :Not enough parameters\r\n");
				continue;
			}
			Client *targ = findClientByNick(nick);
			if (!targ || !chan.hasMember(targ->getFd())) {
				sendReply(client.getFd(), ":ircserv 441 " + client.getNickname()
					+ " " + nick + " " + name + " :They aren't on that channel\r\n");
				continue;
			}
			if (adding)
				chan.addOperator(targ);
			else
				chan.removeOperator(targ->getFd());
			appliedMode += 'o';
			appliedArgs += " " + targ->getNickname();
			anyChange = true;
		}
		else {
			sendReply(client.getFd(), ":ircserv 472 " + client.getNickname()
				+ " " + std::string(1, c) + " :is unknown mode char to me\r\n");
		}

		if (anyChange)
			chan.broadcast(client.getPrefix() + " MODE " + name + " "
				+ appliedMode + appliedArgs + "\r\n", -1);
	}
}
