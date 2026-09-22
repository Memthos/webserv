#include "Client.hpp"

Client::Client()
{
	_socket = -1;
	_address = 0;
	_port = 0;
	std::memset(&_sin, 0, sizeof(sockaddr_in));
	std::memset(&_pollfd, 0, sizeof(pollfd));
	return ;
}

Client::Client(int sock, sockaddr_in sin)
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
	_pollfd = (pollfd){_socket, POLLIN | POLLOUT, 0};
	return ;
}

Client::Client(const Client &other)
{
	if (this != &other)
	{
		_socket = other.getSocket();
		_address = other.getAddress();
		_port = other.getPort();
		_pollfd = other.getPollfd();
		_sin = (sockaddr_in){
			.sin_family = AF_INET,
			.sin_port = htons(_port),
			.sin_addr = {
				.s_addr = htonl(_address)
			}
		};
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
		_pollfd = other.getPollfd();
		_sin = (sockaddr_in){
			.sin_family = AF_INET,
			.sin_port = htons(_port),
			.sin_addr = {
				.s_addr = htonl(_address)
			}
		};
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

pollfd	Client::getPollfd() const
{
	return (_pollfd);
}

void	Client::setPollfdEvents(uint16 events)
{
	_pollfd.events = events;
	return ;
}

std::ostream	&operator<<(std::ostream &os, const Client &client)
{
	os << "Client: { socket: " << client.getSocket() << ", address: " << iptos(client.getAddress()) << ", port: " << client.getPort() << " }";
	return (os);
}
