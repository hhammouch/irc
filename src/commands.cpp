#include "../includes/server.hpp"


static bool isValidNick(const std::string& nick)
{
    //check if a nickname valid 
    // Length: 1 to 9 characters
    // Must start with a letter (a-z, A-Z)
    // Rest can be: letters, digits, - _ [ ] { } \ | `
}

static void sendWelcome(Server& srv, Client& client)
{
// end the welcome messages (001-004)
// Called when a client completes registration
// (has sent correct PASS + NICK + USER)
// These are the standard IRC welcome replies
// that every IRC client expects to receive.
}

static void tryRegister(Server& srv, Client& client)
{
// Try to complete registration
// Registration requires ALL THREE:
// 1. Correct PASS sent (_passOk = true)
// 2. NICK set (not empty)
// 3. USER set (not empty)
// If all three are done → send welcome + mark as registered
}
