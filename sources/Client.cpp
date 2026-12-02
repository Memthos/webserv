#include <cstring>
#include <iostream>

#include "Client.hpp"
#include "utils.hpp"

Client::Client()
{
	_socket = -1;
	_address = 0;
	_port = 0;
	_status = CLIENT_DISCONNECTED;
	std::memset(&_sin, 0, sizeof(sockaddr_in));
	_startTime = time(NULL);
	_timeout = 20;
	return ;
}

Client::Client(int sock, sockaddr_in sin, time_t timeout)
{
	if (-1 == sock)
	{
		*this = Client();
		std::cerr << "Client: Invalid socket provided" << std::endl;
		return ;
	}
	_socket = sock;
	_sin = sin;
	_address = ntohl(sin.sin_addr.s_addr);
	_port = ntohs(sin.sin_port);
	_status = CLIENT_CONNECTED;
	_startTime = time(NULL);
	_timeout = timeout;
	if (_timeout < 0)
		_timeout = 20;
	return ;
}

Client::Client(const Client &other)
{
	if (this != &other)
	{
		_socket = other.getSocket();
		_address = other.getAddress();
		_port = other.getPort();
		_sin = other.getSin();
		_pendingData = other.getData();
		_status = other.getStatus();
		_startTime = other._startTime;
		_timeout = other._timeout;
	}
	return ;
}

Client	&Client::operator=(const Client &other)
{
	if (this != &other)
	{
		_socket = other.getSocket();
		_address = other.getAddress();
		_port = other.getPort();
		_sin = other.getSin();
		_pendingData = other.getData();
		_status = other.getStatus();
	}
	return (*this);
}

Client::~Client()
{
	// close(_socket);
	return ;
}

unsigned int	Client::getAddress() const
{
	return (_address);
}

unsigned short int	Client::getPort() const
{
	return (_port);
}

int	Client::getSocket() const
{
	return (_socket);
}

client_status	Client::getStatus() const
{
	return (_status);
}

void	Client::setStatus(client_status status)
{
	if (status < 0)
		return ;
	_status = status;
	return ;
}

const Request	&Client::getRequest() const
{
	return (_request);
}

Request	&Client::getRequest()
{
	return (_request);
}

void	Client::setRequest(Request &req)
{
	_request = req;
	return ;
}

const std::string	&Client::getData() const
{
	return (_pendingData);
}

time_t	Client::getStartTime() const
{
	return (_startTime);
}

void	Client::resetStartTime()
{
	_startTime = time(NULL);
	return ;
}

time_t	Client::getTimeout() const
{
	return (_timeout);
}

void	Client::clearData()
{
	_pendingData.clear();
	return ;
}

void	Client::addData(const std::string &data)
{
	_pendingData.append(data);
	return ;
}

std::ostream	&operator<<(std::ostream &os, const Client &client)
{
	os << "Client: { socket: " << client.getSocket() << ", address: " << iptos(client.getAddress()) << ", port: " << client.getPort() << " }";
	return (os);
}

sockaddr_in	Client::getSin() const
{
	return (_sin);
}
