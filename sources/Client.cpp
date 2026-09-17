#include "Client.hpp"

Client::Client()
{
	_socket = -1;
	_address = 0;
	_port = 0;
	std::memset(&_sin, 0, sizeof(struct sockaddr_in));
	return ;
}

Client::Client(int sock, struct sockaddr_in sin)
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
	return ;
}

Client::Client(const Client &other)
{
	if (this != &other)
	{
		_socket = dup(other.getSocket());
		if (-1 == _socket)
			std::cerr << "Client: failed tu dup socket: " << strerror(errno) << std::endl;
		_address = other.getAddress();
		_port = other.getPort();
		_sin = (struct sockaddr_in){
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
		if (_socket >= 0)
			close(_socket);
		_socket = dup(other.getSocket());
		if (-1 == _socket)
			std::cerr << "Client: failed to dup socket: " << strerror(errno) << std::endl;
		_address = other.getAddress();
		_port = other.getPort();
		_sin = (struct sockaddr_in){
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
	std::cout << "closed socket: " << _socket << std::endl;
	close(_socket);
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

std::ostream	&operator<<(std::ostream &os, const Client &client)
{
	os << "Client:\n{\n\tsocket: " << client.getSocket() << "\n\taddress: " << iptos(client.getAddress()) << "\n\tport: " << client.getPort() << "\n}";
	return (os);
}
