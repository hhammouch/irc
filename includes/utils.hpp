#ifndef UTILS_HPP
#define UTILS_HPP

# include <string>
# include <vector>

namespace Limits {
    const unsigned int line = 510;
    const unsigned int nickname = 30;
    const unsigned int username = 16;
    const unsigned int channel = 50;
    const unsigned int topic = 300;
    const unsigned int key = 64;
    const unsigned int clients = 256;
    const unsigned int channels = 1024;
    const unsigned int channelsPerClient = 32;
    const unsigned int targets = 32;
    const unsigned int sendQueue = 1048576;
}

std::string toStr(int n);
bool isValidChannelName(const std::string &name);

std::string ircLower(const std::string &s);
std::string replyNick(const std::string &nick);
bool isValidNickname(const std::string &nick);
bool isValidToken(const std::string &value, unsigned int maximum);
bool isValidKey(const std::string &value);
bool parsePositiveInt(const std::string &value, int maximum, int &result);
std::vector<std::string> splitComma(const std::string &s);
std::string wireMessage(const std::string &message);

#endif
