#include "../includes/utils.hpp"
#include "../includes/server.hpp"
#include <sstream>

std::string nextToken(std::string &params)
{
	size_t start = params.find_first_not_of(' ');
	if (start == std::string::npos) {
		params.clear();
		return "";
	}
	size_t end = params.find(' ', start);
	std::string token;
	if (end == std::string::npos) {
		token = params.substr(start);
		params.clear();
	} else {
		token = params.substr(start, end - start);
		params = params.substr(end + 1);
	}
	return token;
}

std::string getTrailing(const std::string &params)
{
	size_t pos = params.find(':');
	if (pos == std::string::npos) {
		size_t start = params.find_first_not_of(' ');
		if (start == std::string::npos)
			return "";
		return params.substr(start);
	}
	return params.substr(pos + 1);
}

std::string toStr(int n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}

bool isValidChannelName(const std::string &name)
{
	return name.size() > 1 && (name[0] == '#' || name[0] == '&');
}

// Walks the client map looking for a matching nickname.
// Returns NULL when nobody is using that nick.
Client *Server::findClientByNick(const std::string &nick)
{
	std::map<int, Client>::iterator it;
	for (it = _clients.begin(); it != _clients.end(); ++it) {
		if (it->second.getNickname() == nick)
			return &it->second;
	}
	return NULL;
}
