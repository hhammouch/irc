#ifndef UTILS_HPP
#define UTILS_HPP

# include <string>

// Small parsing helpers shared by the channel command files
// (chan_join.cpp, chan_msg.cpp, chan_op.cpp, chan_mode.cpp).

// Cuts the first word out of "params" and returns it.
// The word (and the space after it) is erased from params, so calling
// nextToken() again gives you the next argument.
std::string nextToken(std::string &params);

// The trailing part of an IRC message: everything after ':' (or the whole
// rest if there is no colon). Example: "#chan :hello world" -> "hello world".
std::string getTrailing(const std::string &params);

// C++98 has no std::to_string, so we go through a stringstream.
std::string toStr(int n);

// A channel name must start with '#' or '&' and have something after it.
bool isValidChannelName(const std::string &name);

#endif
