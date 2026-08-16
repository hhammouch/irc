#ifndef UTILS_HPP
#define UTILS_HPP

# include <string>

// C++98 has no std::to_string, so we go through a stringstream.
std::string toStr(int n);

// A channel name must start with '#' or '&' and have something after it.
bool isValidChannelName(const std::string &name);

#endif
