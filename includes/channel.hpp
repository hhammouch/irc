#ifndef CHANNEL_HPP
#define CHANNEL_HPP

# include <string>
# include <map>
# include <vector>
# include <algorithm>

class Client;

class Channel
{
    private:
        std::string _name;
        std::string _topic;
        bool        _inviteOnly;
        bool        _topicRestricted;
        std::string _key;
        int         _userLimit;
        std::map<int, Client*> _members;

        std::map<int, Client*> _operators;

        std::vector<int> _inviteList; // invitations belong to a connection, not a nickname

    public:
        Channel(const std::string& name);
        ~Channel();

        const std::string& getName()  const;
        const std::string& getTopic() const;
        const std::string& getKey()   const;
        int                getUserLimit() const;
        bool               isInviteOnly()      const;
        bool               isTopicRestricted() const;

        size_t getMemberCount() const;

        void setTopic(const std::string& topic);
        void setKey(const std::string& key);
        void setUserLimit(int limit);
        void setInviteOnly(bool flag);
        void setTopicRestricted(bool flag);

        void addMember(Client* client);

        void removeMember(int fd);

        bool hasMember(int fd) const;

        void addOperator(Client* client);

        void removeOperator(int fd);

        bool isOperator(int fd) const;

        void addInvite(int fd);

        void removeInvite(int fd);

        bool isInvited(int fd) const;

        void broadcast(const std::string& message, int excludeFd = -1) const;

        std::string getModeString(bool showKey = true) const;

        std::string getNickList() const;

        bool isEmpty() const;
	    const std::map<int, Client*> &getMembers() const;

};

#endif
