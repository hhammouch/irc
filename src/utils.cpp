#include "../includes/utils.hpp"
#include "../includes/server.hpp"
#include <sstream>

std::string toStr(int n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}

bool isValidChannelName(const std::string &name)
{
    if (name.size() < 2 || name.size() > Limits::channel
        || (name[0] != '#' && name[0] != '&'))
        return false;
    for (size_t i = 0; i < name.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (c <= 32 || c == 127 || c == ',' || c == ':') return false;
    }
    return true;
}

// Walks the client map looking for a matching nickname.
// Returns NULL when nobody is using that nick.
Client *Server::findClientByNick(const std::string &nick)
{
	if (nick.empty()) return NULL;
	std::map<int, Client>::iterator it;
	for (it = _clients.begin(); it != _clients.end(); ++it) {
		if (it->second.isRegistered() && !it->second.isClosing()
			&& ircLower(it->second.getNickname()) == ircLower(nick))
			return &it->second;
	}
	return NULL;
}

std::string ircLower(const std::string &s)
{
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] += 'a' - 'A';
        else if (out[i] == '[') out[i] = '{';
        else if (out[i] == ']') out[i] = '}';
        else if (out[i] == '\\') out[i] = '|';
        else if (out[i] == '^') out[i] = '~';
    }
    return out;
}

std::string replyNick(const std::string &nick)
{
    return nick.empty() ? "*" : nick;
}

bool isValidNickname(const std::string &nick)
{
    const std::string first = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ[]\\\x60_^{|}~";
    if (nick.empty() || nick.size() > Limits::nickname
        || first.find(nick[0]) == std::string::npos)
        return false;
    return nick.find_first_not_of(first + "0123456789-") == std::string::npos;
}

bool isValidToken(const std::string &value, unsigned int maximum)
{
    if (value.empty() || value.size() > maximum) return false;
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(value[i]);
        if (c <= 32 || c >= 127 || c == ':' || c == ',' || c == '!' || c == '@')
            return false;
    }
    return true;
}

bool parsePositiveInt(const std::string &value, int maximum, int &result)
{
    if (value.empty()) return false;
    int number = 0;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] < '0' || value[i] > '9') return false;
        int digit = value[i] - '0';
        if (number > (maximum - digit) / 10) return false;
        number = number * 10 + digit;
    }
    if (number < 1 || number > maximum) return false;
    result = number;
    return true;
}

bool isValidKey(const std::string &value)
{
    if (value.empty() || value.size() > Limits::key) return false;
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(value[i]);
        if (c <= 32 || c >= 127 || c == ',') return false;
    }
    return value[0] != ':';
}

// Empty fields are significant in JOIN's positional key list.
std::vector<std::string> splitComma(const std::string &s)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t comma = s.find(',', start);
        out.push_back(s.substr(start, comma == std::string::npos ? comma : comma - start));
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return out;
}

std::string wireMessage(const std::string &message)
{
    size_t length = message.find_first_of("\r\n");
    if (length == std::string::npos) length = message.size();
    if (length > Limits::line) length = Limits::line;
    return message.substr(0, length) + "\r\n";
}
