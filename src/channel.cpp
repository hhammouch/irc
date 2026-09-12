#include "../includes/channel.hpp"
#include "../includes/client.hpp"

#include <sys/socket.h>
#include <sstream>

Channel::Channel(const std::string& name)
    : _name(name),
      _topic(""),
      _inviteOnly(false),
      _topicRestricted(false),
      _key(""),
      _userLimit(0)
{}

Channel::~Channel() {}

const std::string& Channel::getName()  const { return _name;  }
const std::string& Channel::getTopic() const { return _topic; }
const std::string& Channel::getKey()   const { return _key;   }
int                Channel::getUserLimit()        const { return _userLimit;        }
bool               Channel::isInviteOnly()        const { return _inviteOnly;       }
bool               Channel::isTopicRestricted()   const { return _topicRestricted;  }

size_t Channel::getMemberCount() const { return _members.size(); }


const std::map<int, Client*> &Channel::getMembers() const { return _members; }

bool Channel::isEmpty() const {
	return _members.empty();
}


void Channel::setTopic(const std::string& topic)    { _topic = topic;             }
void Channel::setKey(const std::string& key)         { _key   = key;               }
void Channel::setUserLimit(int limit)                { _userLimit = limit;          }
void Channel::setInviteOnly(bool flag)               { _inviteOnly = flag;          }
void Channel::setTopicRestricted(bool flag)          { _topicRestricted = flag;     }

void Channel::addMember(Client* client)
{
    _members.insert(std::make_pair(client->getFd(), client));
}

void Channel::removeMember(int fd)
{
    _members.erase(fd);
    _operators.erase(fd);
    removeInvite(fd);
}


bool Channel::hasMember(int fd) const
{
    return _members.count(fd) == 1;
}

void Channel::addOperator(Client* client)
{
    _operators.insert(std::make_pair(client->getFd(), client));
}

void Channel::removeOperator(int fd)
{
    _operators.erase(fd);
}

bool Channel::isOperator(int fd) const
{
    return _operators.count(fd) == 1;
}

void Channel::addInvite(int fd)
{
    if (!isInvited(fd))
        _inviteList.push_back(fd);
}

void Channel::removeInvite(int fd)
{
    std::vector<int>::iterator it = std::find(_inviteList.begin(), _inviteList.end(), fd);
    if (it != _inviteList.end())
        _inviteList.erase(it);
}

bool Channel::isInvited(int fd) const
{
    return std::find(_inviteList.begin(), _inviteList.end(), fd) != _inviteList.end();
}

void Channel::broadcast(const std::string& message, int excludeFd) const
{
    std::map<int, Client*>::const_iterator it;
    for (it = _members.begin(); it != _members.end(); ++it)
    {
        int fd = it->first;
        if (fd == excludeFd)
            continue;
        it->second->appendOutBuffer(message);
    }
}

std::string Channel::getModeString(bool showKey) const
{
    std::string flags = "+";
    std::string params = "";

    if (_inviteOnly)      flags += "i";
    if (_topicRestricted) flags += "t";
    if (!_key.empty())
    {
        flags  += "k";
        params += showKey ? " " + _key : " *";
    }
    if (_userLimit > 0)
    {
        flags += "l";
        std::ostringstream oss;
        oss << _userLimit;
        params += " " + oss.str();
    }

    return flags + params;
}

std::string Channel::getNickList() const
{
    std::string list;
    std::map<int, Client*>::const_iterator it;
    for (it = _members.begin(); it != _members.end(); ++it)
    {
        if (!list.empty())
            list += " ";
        if (isOperator(it->first))
            list += "@";
        list += it->second->getNickname();
    }
    return list;
}
