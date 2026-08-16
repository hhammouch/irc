#include "../includes/parsed_cmds.hpp"

ParsedCmd::ParsedCmd() : _prefix(""), _name(""), _params() {}

ParsedCmd::ParsedCmd(std::string prefix, std::string name, std::vector<std::string> params) : _prefix(prefix), _name(name), _params(params) {}	

ParsedCmd::ParsedCmd(const ParsedCmd& copy) : _prefix(copy._prefix), _name(copy._name), _params(copy._params) {}

ParsedCmd& ParsedCmd::operator=(const ParsedCmd& copy)
{
	if(this != &copy)
	{
		_prefix = copy._prefix;
		_name = copy._name;
		_params = copy._params;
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

