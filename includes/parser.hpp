#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>
#include "parsed_cmds.hpp"

class Parser
{
    public:
        Parser();
        Parser(const Parser& copy);
        Parser& operator=(const Parser& copy);
        ParsedCmd parse(const std::string& input);
        ~Parser();

        std::vector<std::string> extractMessages(std::string& buffer);
};

#endif

