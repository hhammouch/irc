#include "../includes/channel.hpp"
#include "../includes/client.hpp"

#include <sys/socket.h>  // send()
#include <sstream>       // std::ostringstream (C++98 safe int-to-string)

// ─────────────────────────────────────────────────────────────────────────────
// Construction / Destruction
// ─────────────────────────────────────────────────────────────────────────────

Channel::Channel(const std::string& name)
    : _name(name),
      _topic(""),
      _inviteOnly(false),
      _topicRestricted(false),
      _key(""),
      _userLimit(0)   // 0 means "no limit"
{}

Channel::~Channel() {}

// ─────────────────────────────────────────────────────────────────────────────
// Getters
// ─────────────────────────────────────────────────────────────────────────────

const std::string& Channel::getName()  const { return _name;  }
const std::string& Channel::getTopic() const { return _topic; }
const std::string& Channel::getKey()   const { return _key;   }
int                Channel::getUserLimit()        const { return _userLimit;        }
bool               Channel::isInviteOnly()        const { return _inviteOnly;       }
bool               Channel::isTopicRestricted()   const { return _topicRestricted;  }

// std::map::size() returns the number of key-value pairs → member count.
size_t Channel::getMemberCount() const { return _members.size(); }


const std::map<int, Client*> &Channel::getMembers() const { return _members; }

bool Channel::isEmpty() const {
	return _members.empty();
}


// ─────────────────────────────────────────────────────────────────────────────
// Setters (called by _cmdMode in commands.cpp)
// ─────────────────────────────────────────────────────────────────────────────

void Channel::setTopic(const std::string& topic)    { _topic = topic;             }
void Channel::setKey(const std::string& key)         { _key   = key;               }
void Channel::setUserLimit(int limit)                { _userLimit = limit;          }
void Channel::setInviteOnly(bool flag)               { _inviteOnly = flag;          }
void Channel::setTopicRestricted(bool flag)          { _topicRestricted = flag;     }

// ─────────────────────────────────────────────────────────────────────────────
// Member management
// ─────────────────────────────────────────────────────────────────────────────

// std::map::insert(std::make_pair(key, value)):
//   Inserts a new key-value pair only if the key doesn't already exist.
//   We use the client's fd as the key because it's unique per connection.
void Channel::addMember(Client* client)
{
    _members.insert(std::make_pair(client->getFd(), client));
}

// std::map::erase(key): removes the entry with that key (O(log n)).
// We must also remove from _operators, because if an op leaves the channel
// they are no longer an operator (channel might be destroyed anyway).
void Channel::removeMember(int fd)
{
    _members.erase(fd);
    _operators.erase(fd);
}


// std::map::count(key): returns 1 if key exists, 0 otherwise (O(log n)).
// Used before any per-member operation to verify membership.
bool Channel::hasMember(int fd) const
{
    return _members.count(fd) == 1;
}

// ─────────────────────────────────────────────────────────────────────────────
// Operator management
// ─────────────────────────────────────────────────────────────────────────────

// Adds the client to the _operators map.
// Pre-condition: client must already be a member (addMember called first).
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

// ─────────────────────────────────────────────────────────────────────────────
// Invite-list management
// ─────────────────────────────────────────────────────────────────────────────

// Push the nick onto the invite list so they can bypass +i on JOIN.
void Channel::addInvite(const std::string& nick)
{
    // Avoid duplicates so the list doesn't grow unboundedly.
    if (!isInvited(nick))
        _inviteList.push_back(nick);
}

// std::find searches [begin, end) for the first element equal to nick.
// Returns end() if not found → isInvited returns false in that case.
bool Channel::isInvited(const std::string& nick) const
{
    return std::find(_inviteList.begin(), _inviteList.end(), nick) != _inviteList.end();
}

// ─────────────────────────────────────────────────────────────────────────────
// Broadcasting
// ─────────────────────────────────────────────────────────────────────────────

// Iterates over every member and calls send() on their socket fd.
// excludeFd is used to skip the sender (they don't need to see their own message).
// send() with MSG_NOSIGNAL prevents the server from crashing with SIGPIPE
// if a client disconnects mid-send (the kernel returns EPIPE instead).
void Channel::broadcast(const std::string& message, int excludeFd) const
{
    std::map<int, Client*>::const_iterator it;
    for (it = _members.begin(); it != _members.end(); ++it)
    {
        int fd = it->first;
        if (fd == excludeFd)
            continue;
        // send() may not send all bytes at once on a busy socket,
        // but for IRC messages (<512 bytes) this is almost never an issue.
        send(fd, message.c_str(), message.size(), MSG_NOSIGNAL);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Utility
// ─────────────────────────────────────────────────────────────────────────────

// Builds the current active-mode string, e.g. "+it", "+k secret", "+l 10".
// The IRC convention is: flag letters come after '+', params (if any) follow
// separated by spaces.  No params → just the flag chars.
std::string Channel::getModeString() const
{
    std::string flags = "+";
    std::string params = "";

    if (_inviteOnly)      flags += "i";
    if (_topicRestricted) flags += "t";
    if (!_key.empty())
    {
        flags  += "k";
        params += " " + _key;
    }
    if (_userLimit > 0)
    {
        flags += "l";
        // std::ostringstream is the C++98-safe way to convert int → string
        // (std::to_string is C++11 only).
        std::ostringstream oss;
        oss << _userLimit;
        params += " " + oss.str();
    }

    // If no modes are active, return "+", otherwise "+<flags> <params>".
    return flags + params;
}

// Builds the space-separated nick list for RPL_NAMREPLY (numeric 353).
// Operators are prefixed with '@' as required by the IRC protocol so that
// client UIs can display the op symbol next to their name.
std::string Channel::getNickList() const
{
    std::string list;
    std::map<int, Client*>::const_iterator it;
    for (it = _members.begin(); it != _members.end(); ++it)
    {
        if (!list.empty())
            list += " ";
        // Prefix '@' if this fd is an operator, otherwise no prefix.
        if (isOperator(it->first))
            list += "@";
        list += it->second->getNickname();
    }
    return list;
}
