#include "includes/server.hpp"

bool g_running = true;

static void signalHandler(int sig)
{
	(void)sig;
	g_running = false;
	std::cout << "\nShutting down..." << std::endl;
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::cerr << "Usage: ./ircserv <port> <password>" << std::endl;
		return (1);
	}

	int port = std::atoi(argv[1]);
	if (port <= 1024 || port > 65535)
    {
        std::cerr << "Error: port must be between 1024 and 65535" << std::endl;
        return (1);
    }

	std::string password = argv[2];
	if (password.empty()) {
		std::cerr << "Error: password cannot be empty" << std::endl;
		return (1);
	}
	signal(SIGINT, signalHandler);
	signal(SIGQUIT, signalHandler);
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

	// std::cout << "starting IRC server..." << std::endl;
	// std::cout << "port: " << port << " | password: " << password << std::endl;

	return 0;
}