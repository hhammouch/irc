#include "../includes/parsed_cmds.hpp"

ParsedCmd::ParsedCmd() : _prefix(""), _name(""), _params(), _valid(false) {}

ParsedCmd::ParsedCmd(std::string prefix, std::string name, std::vector<std::string> params, bool valid)
    : _prefix(prefix), _name(name), _params(params), _valid(valid) {}

ParsedCmd::ParsedCmd(const ParsedCmd& copy)
    : _prefix(copy._prefix), _name(copy._name), _params(copy._params), _valid(copy._valid) {}

ParsedCmd& ParsedCmd::operator=(const ParsedCmd& copy)
{
	if(this != &copy)
	{
		_prefix = copy._prefix;
		_name = copy._name;
		_params = copy._params;
		_valid = copy._valid;
	}
	return *this;
}

ParsedCmd::~ParsedCmd() {}

const std::string& ParsedCmd::getPrefix() const
{
	return _prefix;
}

const std::string& ParsedCmd::getName() const
{
	return _name;
}

const std::vector<std::string>& ParsedCmd::getParams() const
{
	return _params;
}

bool ParsedCmd::isValid() const { return _valid; }
