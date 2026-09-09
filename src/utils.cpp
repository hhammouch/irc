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
	return name.size() > 1 && (name[0] == '#' || name[0] == '&');
}

std::vector<std::string> splitComma(const std::string &s)
{
	std::vector<std::string> out;
	size_t start = 0;
	while (start <= s.size()) {
		size_t comma = s.find(',', start);
		if (comma == std::string::npos) {
			out.push_back(s.substr(start));
			break;
		}
		out.push_back(s.substr(start, comma - start));
		start = comma + 1;
	}
	return out;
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
