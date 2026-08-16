#include "../includes/parser.hpp"

Parser::Parser() {}

Parser::Parser(const Parser& copy)
{
    (void)copy;
}

Parser& Parser::operator=(const Parser& copy)
{
    (void)copy;
    return *this;
}

ParsedCmd Parser::parse(const std::string& input)
{
	std::string					msg = input;
	std::string					prefix;
	std::size_t					pos;
	std::string					cmd;
	std::vector<std::string>	params;

	if (!msg.empty() && msg[msg.size() - 1] == '\n')
		msg.erase(msg.size() - 1);
	if (!msg.empty() && msg[msg.size() - 1] == '\r')
		msg.erase(msg.size() - 1);

	if(!msg.empty() && msg[0] == ':')
	{
		pos = msg.find(' ');

		if(pos != std::string::npos)
		{
			prefix = msg.substr(1, pos - 1);
			msg.erase(0, pos + 1);
		}
	}

	while (!msg.empty() && msg[0] == ' ')
		msg.erase(0, 1);
	
	pos = msg.find(' ');

	if(pos != std::string::npos)
	{
		cmd = msg.substr(0, pos);
		msg.erase(0, pos + 1);
	}
	else
	{
		cmd = msg;
		msg.clear();
	}

	for (size_t i = 0; i < cmd.size(); i++)
		cmd[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd[i])));

	while (!msg.empty())
	{
		while (!msg.empty() && msg[0] == ' ')
			msg.erase(0, 1);

		if (msg.empty())
			break;

		if (msg[0] == ':')
		{
			params.push_back(msg.substr(1));
			break;
		}

		pos = msg.find(' ');

		if (pos != std::string::npos)
		{
			params.push_back(msg.substr(0, pos));
			msg.erase(0, pos + 1);
		}
		else
		{
			params.push_back(msg);
			msg.clear();
		}
	}

	if(cmd == "USER" && params.size() == 4)
	{
		std::string userParams = params[0] + " "
								+ params[1] + " "
								+ params[2] + " :"
								+ params[3];
		params.clear();
		params.push_back(userParams);
	}
	return ParsedCmd(prefix, cmd, params);
}

std::vector<std::string> Parser::extractMessages(std::string& buffer)
{
	std::vector<std::string> messages;
	std::size_t pos;

	while (true)
	{
		pos = buffer.find("\n");
		if (pos == std::string::npos)
			break;
		
		messages.push_back(buffer.substr(0, pos + 1));
		buffer.erase(0, pos + 1);
	}

	return messages;
}

Parser::~Parser() {}
