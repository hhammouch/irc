#ifndef PARSED_CMDS_HPP
#define PARSED_CMDS_HPP

#include <string>
#include <vector>

class ParsedCmd 
{
    private:
        std::string                 _prefix;
        std::string                 _name;
        std::vector<std::string>    _params;
        bool                       _valid;
    public:
        ParsedCmd();
        ParsedCmd(std::string prefix, std::string name, std::vector<std::string> params, bool valid = true);
        ParsedCmd(const ParsedCmd& copy);
        ParsedCmd& operator=(const ParsedCmd& copy);
        ~ParsedCmd();

        const std::string& getPrefix() const;
        const std::string& getName() const;
        const std::vector<std::string>& getParams() const;
        bool isValid() const;
};

#endif
