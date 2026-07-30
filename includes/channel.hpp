#ifndef CHANNEL_HPP
#define CHANNEL_HPP

# include <string>
# include <map>
# include <vector>
# include <algorithm>

// Forward-declare Client so we can use Client* without a circular include.
// channel.hpp -> references Client*
// client.hpp  -> references Channel names (strings only, no Channel*)
// So we only need a forward declaration here, not the full header.
class Client;

class Channel
{
    private:
        // ── Identity ─────────────────────────────────────────────────────────
        std::string _name;   // channel name, e.g. "#general"
        std::string _topic;  // current topic string (empty = no topic set)

        // ── Mode flags ───────────────────────────────────────────────────────
        // Each bool maps to one of the 5 required MODE flags (+i / +t / +k / +l)
        bool        _inviteOnly;        // +i  → only invited users may join
        bool        _topicRestricted;   // +t  → only operators may change topic
        std::string _key;               // +k  → password; empty = no key set
        int         _userLimit;         // +l  → max users; 0 = no limit

        // ── Members ──────────────────────────────────────────────────────────
        // We store pointers to Client objects that live in the Server's _clients map.
        // Key = file-descriptor (same key as Server::_clients) so lookups are O(log n).
        std::map<int, Client*> _members;    // all clients currently in the channel
        std::map<int, Client*> _operators;  // subset of _members who have op (+o) status

        // ── Invite list ──────────────────────────────────────────────────────
        // When a user is /INVITE'd, their nick goes here so they can bypass +i.
        std::vector<std::string> _inviteList;

    public:
        // ── Construction ─────────────────────────────────────────────────────
        Channel(const std::string& name);
        ~Channel();

        // ── Getters ──────────────────────────────────────────────────────────
        const std::string& getName()  const;
        const std::string& getTopic() const;
        const std::string& getKey()   const;
        int                getUserLimit() const;
        bool               isInviteOnly()      const;
        bool               isTopicRestricted() const;

        // Returns the number of clients currently in the channel.
        size_t getMemberCount() const;

        // Returns a read-only reference to the members map (fd → Client*).
        const std::map<int, Client*>& getMembers() const;

        // ── Setters (used by MODE command) ────────────────────────────────────
        void setTopic(const std::string& topic);
        void setKey(const std::string& key);
        void setUserLimit(int limit);
        void setInviteOnly(bool flag);
        void setTopicRestricted(bool flag);

        // ── Member management ─────────────────────────────────────────────────
        // Add a client pointer to _members.
        void addMember(Client* client);

        // Remove the client with the given fd from _members and _operators.
        void removeMember(int fd);

        // Returns true if the client with this fd is in the channel.
        bool hasMember(int fd) const;

        // ── Operator management ───────────────────────────────────────────────
        // Grant operator status to the client (adds to _operators map).
        void addOperator(Client* client);

        // Revoke operator status from the client with this fd.
        void removeOperator(int fd);

        // Returns true if the client with this fd has operator status.
        bool isOperator(int fd) const;

        // ── Invite-list management ────────────────────────────────────────────
        // Add a nickname to the invite list (called by INVITE command).
        void addInvite(const std::string& nick);

        // Returns true if the given nickname is on the invite list.
        bool isInvited(const std::string& nick) const;

        // ── Broadcasting ─────────────────────────────────────────────────────
        // Send a formatted IRC message to every member of the channel.
        // If excludeFd >= 0, that client is skipped (used so the sender
        // doesn't receive their own message back).
        void broadcast(const std::string& message, int excludeFd = -1) const;

        // ── Utility ──────────────────────────────────────────────────────────
        // Build the MODE string that represents the channel's current modes,
        // e.g. "+itk" or "+l 10". Used by MODE and JOIN numeric replies.
        std::string getModeString() const;

        // Build the space-separated nick list for RPL_NAMREPLY (353).
        // Ops are prefixed with '@'.
        std::string getNickList() const;
};

#endif
