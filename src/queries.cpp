#include "../includes/server.hpp"
#include <set>
#include <algorithm>

static bool sharesChannel(const Client &first, const Client &second)
{
    if (first.getFd() == second.getFd()) return true;
    const std::vector<std::string> &left = first.getChannels();
    const std::vector<std::string> &right = second.getChannels();
    for (size_t i = 0; i < left.size(); ++i)
        if (std::find(right.begin(), right.end(), left[i]) != right.end()) return true;
    return false;
}

void Server::sendNames(Client &client, const Channel &channel)
{
    const std::string prefix = ":ircserv 353 " + client.getNickname() + " = " + channel.getName() + " :";
    std::string line = prefix;
    const std::map<int, Client *> &members = channel.getMembers();
    for (std::map<int, Client *>::const_iterator it = members.begin(); it != members.end(); ++it) {
        std::string nick = channel.isOperator(it->first) ? "@" : "";
        nick += it->second->getNickname();
        if (line.size() + nick.size() + 1 > Limits::line) {
            sendReply(client.getFd(), line);
            line = prefix;
        }
        if (line.size() > prefix.size()) line += ' ';
        line += nick;
    }
    if (line.size() > prefix.size()) sendReply(client.getFd(), line);
    numeric(client, "366", channel.getName() + " :End of /NAMES list");
}

void Server::cmdNames(Client &client, const std::vector<std::string> &params)
{
    if (params.empty() || params[0].empty()) {
        for (std::map<std::string, Channel>::const_iterator it = _channels.begin(); it != _channels.end(); ++it)
            sendNames(client, it->second);
        numeric(client, "366", "* :End of /NAMES list");
        return;
    }
    std::vector<std::string> names = splitComma(params[0]);
    if (names.size() > Limits::targets) { numeric(client, "407", "* :Too many targets"); return; }
    std::set<std::string> handled;
    for (size_t i = 0; i < names.size(); ++i) {
        if (!handled.insert(ircLower(names[i])).second) continue;
        std::map<std::string, Channel>::const_iterator it = _channels.find(ircLower(names[i]));
        if (it == _channels.end()) numeric(client, "366", replyNick(names[i]) + " :End of /NAMES list");
        else sendNames(client, it->second);
    }
}

void Server::cmdList(Client &client, const std::vector<std::string> &params)
{
    std::set<std::string> requested;
    if (!params.empty() && !params[0].empty()) {
        std::vector<std::string> names = splitComma(params[0]);
        if (names.size() > Limits::targets) { numeric(client, "407", "* :Too many targets"); return; }
        for (size_t i = 0; i < names.size(); ++i) requested.insert(ircLower(names[i]));
    }
    numeric(client, "321", "Channel :Users Name");
    for (std::map<std::string, Channel>::const_iterator it = _channels.begin(); it != _channels.end(); ++it)
        if (requested.empty() || requested.count(it->first))
            numeric(client, "322", it->second.getName() + " "
                + toStr(it->second.getMemberCount()) + " :" + it->second.getTopic());
    numeric(client, "323", ":End of /LIST");
}

void Server::cmdWho(Client &client, const std::vector<std::string> &params)
{
    const std::string target = params.empty() || params[0].empty() ? "*" : params[0];
    std::map<std::string, Channel>::const_iterator channel = _channels.find(ircLower(target));
    for (std::map<int, Client>::const_iterator it = _clients.begin(); it != _clients.end(); ++it) {
        const Client &peer = it->second;
        if (!peer.isRegistered() || peer.isClosing()) continue;
        if (peer.isInvisible() && ircLower(target) != ircLower(peer.getNickname())
            && !sharesChannel(client, peer)) continue;
        if (channel != _channels.end()) {
            if (!channel->second.hasMember(peer.getFd())) continue;
            if (params.size() > 1 && params[1] == "o" && !channel->second.isOperator(peer.getFd())) continue;
        } else if (target != "*" && target != "0" && ircLower(target) != ircLower(peer.getNickname()))
            continue;
        const std::string name = channel == _channels.end() ? "*" : channel->second.getName();
        std::string status = "H";
        if (channel != _channels.end() && channel->second.isOperator(peer.getFd())) status += '@';
        numeric(client, "352", name + " " + peer.getUsername() + " " + peer.getHostname()
            + " ircserv " + peer.getNickname() + " " + status + " :0 " + peer.getRealname());
    }
    numeric(client, "315", target + " :End of /WHO list");
}

void Server::cmdWhois(Client &client, const std::vector<std::string> &params)
{
    if (params.empty() || params.back().empty()) { numeric(client, "431", ":No nickname given"); return; }
    std::vector<std::string> names = splitComma(params.back());
    if (names.size() > Limits::targets) { numeric(client, "407", "* :Too many targets"); return; }
    std::set<std::string> handled;
    for (size_t i = 0; i < names.size(); ++i) {
        if (!handled.insert(ircLower(names[i])).second) continue;
        Client *peer = findClientByNick(names[i]);
        if (!peer) {
            numeric(client, "401", replyNick(names[i]) + " :No such nick/channel");
            numeric(client, "318", replyNick(names[i]) + " :End of /WHOIS list");
            continue;
        }
        const std::string &nick = peer->getNickname();
        numeric(client, "311", nick + " " + peer->getUsername() + " " + peer->getHostname() + " * :" + peer->getRealname());
        numeric(client, "312", nick + " ircserv :42 IRC server");
        const std::string prefix = ":ircserv 319 " + client.getNickname() + " " + nick + " :";
        std::string line = prefix;
        const std::vector<std::string> &channels = peer->getChannels();
        for (size_t j = 0; j < channels.size(); ++j) {
            std::map<std::string, Channel>::const_iterator channel = _channels.find(channels[j]);
            if (channel == _channels.end()) continue;
            std::string name = channel->second.isOperator(peer->getFd()) ? "@" : "";
            name += channel->second.getName();
            if (line.size() + name.size() + 1 > Limits::line) {
                sendReply(client.getFd(), line);
                line = prefix;
            }
            if (line.size() > prefix.size()) line += ' ';
            line += name;
        }
        if (line.size() > prefix.size()) sendReply(client.getFd(), line);
        numeric(client, "318", nick + " :End of /WHOIS list");
    }
}

void Server::cmdMotd(Client &client)
{
    numeric(client, "375", ":- ircserv Message of the day -");
    numeric(client, "372", ":- Welcome. Use /join #channel to start chatting.");
    numeric(client, "376", ":End of /MOTD command");
}

void Server::numeric(Client &client, const std::string &code, const std::string &body)
{
    sendReply(client.getFd(), ":ircserv " + code + " " + replyNick(client.getNickname()) + " " + body);
}

void Server::tryRegister(Client &client)
{
    if (client.isRegistered() || client.isClosing() || client.isCapNegotiating()
        || !client.isPassCorrect() || client.getNickname().empty()
        || client.getUsername().empty() || client.getRealname().empty())
        return;
    client.setRegistered(true);
    numeric(client, "001", ":Welcome to the IRC server " + client.getPrefix().substr(1));
    numeric(client, "002", ":Your host is ircserv, running version ft_irc-1.0");
    cmdMotd(client);
}

void Server::cmdCap(Client &client, const std::vector<std::string> &params)
{
    if (params.empty()) { numeric(client, "461", "CAP :Not enough parameters"); return; }
    const std::string target = replyNick(client.getNickname());
    if (params[0] == "LS") {
        if (!client.isRegistered()) client.setCapNegotiating(true);
        sendReply(client.getFd(), ":ircserv CAP " + target + " LS :");
    } else if (params[0] == "LIST")
        sendReply(client.getFd(), ":ircserv CAP " + target + " LIST :");
    else if (params[0] == "REQ") {
        if (!client.isRegistered()) client.setCapNegotiating(true);
        sendReply(client.getFd(), ":ircserv CAP " + target + " NAK :" + (params.size() > 1 ? params[1] : ""));
    } else if (params[0] == "END") {
        client.setCapNegotiating(false);
        tryRegister(client);
    } else numeric(client, "410", params[0] + " :Invalid CAP command");
}

void Server::cmdUserMode(Client &client, const std::vector<std::string> &params)
{
    if (ircLower(params[0]) != ircLower(client.getNickname())) {
        numeric(client, "502", ":Cannot change mode for other users");
        return;
    }
    if (params.size() == 1 || params[1].empty()) {
        numeric(client, "221", client.isInvisible() ? "+i" : "+");
        return;
    }
    bool adding = true;
    for (size_t i = 0; i < params[1].size(); ++i) {
        const char flag = params[1][i];
        if (flag == '+' || flag == '-') { adding = flag == '+'; continue; }
        if (flag != 'i') {
            numeric(client, "501", ":Unknown user MODE flag");
            continue;
        }
        client.setInvisible(adding);
        sendReply(client.getFd(), client.getPrefix() + " MODE " + client.getNickname()
            + (adding ? " :+i" : " :-i"));
    }
}
