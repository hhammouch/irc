#include "../includes/client.hpp"
#include "../includes/utils.hpp"

Client::Client() : _fd(-1), _passCorrect(false), _registered(false),
	_invisible(false), _capNegotiating(false), _closing(false),
	_readClosed(false), _queueExceeded(false), _closingAt(0) {}

Client::Client(int fd) : _fd(fd), _passCorrect(false), _registered(false),
	_invisible(false), _capNegotiating(false), _closing(false),
	_readClosed(false), _queueExceeded(false), _closingAt(0) {}

Client::~Client() {}

int     Client::getFd() const{
	return _fd;
}

const   std::string &Client::getNickname () const{
	return _nickName;
}

const   std::string &Client::getUsername () const{
	return _userName;
}

const   std::string &Client::getRealname () const{
	return _realName;
}

const   std::string &Client::getHostname () const{
	return _hostName;
}

std::string &Client::getBuffer (){
	return _buffer;
}

bool Client::isPassCorrect () const{
	return _passCorrect;
}

bool Client::isRegistered() const{
	return _registered;
}

const std::vector<std::string>& Client::getChannels() const{
	return _channels;
}


void Client::setNickname(const std::string &nick){
	_nickName = nick;
}

void Client::setUsername(const std::string &user){
	_userName = user;
}

void Client::setRealname(const std::string &real){
	_realName = real;
}

void Client::setHostname(const std::string &host){
	_hostName = host;
}

void Client::setPassCorrect(bool ok){
	_passCorrect = ok;
}

void Client::setRegistered(bool reg){
	_registered = reg;
}

// in TCP datqa katwsel as chunks so kanjm3o ta iwsl line kamel (\r or \n)
void Client::appendBuffer(const std::string& data) {
	_buffer += data;
}

std::string &Client::getOutBuffer() {
	return _outBuffer;
}

void Client::appendOutBuffer(const std::string& data) {
	if (_closing || _queueExceeded) return;
	std::string message = wireMessage(data);
	if (_outBuffer.size() + message.size() > Limits::sendQueue) {
		_queueExceeded = true;
		return;
	}
	_outBuffer += message;
}


void Client::addChannel(const std::string &name){
	if (!isInChannel(name)) 
		_channels.push_back(ircLower(name));
}

void Client::removeChannel(const std::string &name)
{
	std::vector<std::string>::iterator it;
	it = std::find(_channels.begin(), _channels.end(), ircLower(name));
	if (it != _channels.end())
		_channels.erase(it);
}

bool Client::isInChannel(const std::string &name) const{
	return std::find(_channels.begin(), _channels.end(), ircLower(name)) != _channels.end();
}


// example: ":Akirus!akirus@1localhost" -> prefix is required by irc protocol
std::string Client::getPrefix() const
{
	std::string nick;
	if (_nickName.empty())
		nick = "*";
	else
		nick = _nickName;
	
	std::string user;
	if (_userName.empty())
		user = "*";
	else
		user = _userName;

	std::string host;
	if (_hostName.empty())
		host = "*";
	else
		host = _hostName;

	return (":" + nick + "!" + user + "@" + host);
}


// Closing is deferred until queued replies have been sent or the deadline expires.
bool Client::isInvisible() const { return _invisible; }
bool Client::isCapNegotiating() const { return _capNegotiating; }
bool Client::isClosing() const { return _closing; }
bool Client::isReadClosed() const { return _readClosed; }
bool Client::queueExceeded() const { return _queueExceeded; }
std::time_t Client::closingAt() const { return _closingAt; }
void Client::setInvisible(bool invisible) { _invisible = invisible; }
void Client::setCapNegotiating(bool active) { _capNegotiating = active; }
void Client::setReadClosed() { _readClosed = true; }
void Client::setClosing() {
	if (!_closing) _closingAt = std::time(NULL);
	_closing = true;
}
