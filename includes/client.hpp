#ifndef CLIENT_HPP
#define CLIENT_HPP

# include <ctime>
# include <string>
# include <vector>
# include <algorithm>

class Client
{
	private:
		int							_fd; // socket fd
		std::string					_nickName; 
		std::string					_userName;
		std::string					_realName;
		std::string					_hostName; // client ip address
		std::string					_buffer; // incoming data buffer
		std::string					_outBuffer; // outgoing data buffer
		bool						_passCorrect; // True if correct PASS was sent
		bool						_registered; // true after NICK + USER are both set
		std::vector<std::string>	_channels; // channels li fihom had lclient (ma3reftch nktenha blenglish)
		// Extra state needed to finish replies safely and negotiate with IRC clients.
		bool _invisible;
		bool _capNegotiating;
		bool _closing;
		bool _readClosed;
		bool _queueExceeded;
		std::time_t _closingAt;
	public:
		Client();
		Client(int fd);
		~Client();

	int					getFd() const;
	const std::string	&getNickname() const;
	const std::string	&getUsername() const;
	const std::string	&getRealname() const;
	const std::string	&getHostname() const;
	std::string			&getBuffer();
	std::string			&getOutBuffer();
	bool				isPassCorrect() const;
	bool				isRegistered() const;
	const std::vector<std::string>	&getChannels() const;


	void setNickname(const std::string &nick);
	void setUsername(const std::string &user);
	void setRealname(const std::string &real);
	void setHostname(const std::string &host);
	void setPassCorrect(bool ok);
	void setRegistered(bool reg);

	bool isInvisible() const;
	bool isCapNegotiating() const;
	bool isClosing() const;
	bool isReadClosed() const;
	bool queueExceeded() const;
	std::time_t closingAt() const;
	void setInvisible(bool invisible);
	void setCapNegotiating(bool active);
	void setClosing();
	void setReadClosed();

	void appendBuffer(const std::string& data);
	void appendOutBuffer(const std::string& data);

	void addChannel(const std::string &name);
	void removeChannel(const std::string &name);
	bool isInChannel(const std::string &name) const;

	//irc prefix: (:nick!user@host)
	std::string getPrefix() const;

};

#endif
