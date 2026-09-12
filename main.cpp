#include "includes/server.hpp"

volatile sig_atomic_t g_running = 1;

static void signalHandler(int sig)
{
	(void)sig;
	g_running = false;
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::cerr << "Usage: ./ircserv <port> <password>" << std::endl;
		return (1);
	}

	int port = 0;
	if (!parsePositiveInt(argv[1], 65535, port))
    {
        std::cerr << "Error: port must contain only digits and be between 1 and 65535" << std::endl;
        return (1);
    }

	std::string password = argv[2];
	if (!isValidKey(password)) {
		std::cerr << "Error: password must be a valid 1-64 character IRC key" << std::endl;
		return (1);
	}
	signal(SIGINT, signalHandler);
	signal(SIGQUIT, signalHandler);
	signal(SIGTERM, signalHandler);
	signal(SIGPIPE, SIG_IGN);
	try
	{
		Server server(port, password);
		server.runServer();
	}
	catch(const std::exception& e)
	{
		std::cerr << "error:" << e.what() << '\n';
		return (1);
	}
	return 0;
}
