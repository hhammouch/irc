#include "../includes/client.hpp"

Client::Client() : _fd(-1), _passCorrect(false), _registered(false) {}

Client::Client(int fd) : _fd(fd), _passCorrect(false), _registered(false) {}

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
	_outBuffer += data;
}


void Client::addChannel(const std::string &name){
	if (!isInChannel(name)) 
		_channels.push_back(name);
}

void Client::removeChannel(const std::string &name)
{
	std::vector<std::string>::iterator it;
	it = std::find(_channels.begin(), _channels.end(), name);
	if (it != _channels.end())
		_channels.erase(it);
}

bool Client::isInChannel(const std::string &name) const{
	return std::find(_channels.begin(), _channels.end(), name) != _channels.end();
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


