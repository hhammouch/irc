#ifndef UTILS_HPP
#define UTILS_HPP

# include <string>
# include <vector>

std::string toStr(int n);
bool isValidChannelName(const std::string &name);
std::vector<std::string> splitComma(const std::string &s);

#endif
