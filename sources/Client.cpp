#include "Client.hpp"

Client::Client()
{
	_socket = -1;
	_address = 0;
	_port = 0;
	_status = CLIENT_DISCONNECTED;
	std::memset(&_sin, 0, sizeof(sockaddr_in));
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
	_status = CLIENT_CONNECTED;
	return ;
}

Client::Client(const Client &other)
{
	if (this != &other)
	{
		_socket = other.getSocket();
		_address = other.getAddress();
		_port = other.getPort();
		_sin = (sockaddr_in){
			.sin_family = AF_INET,
			.sin_port = htons(_port),
			.sin_addr = {
				.s_addr = htonl(_address)
			}
		};
		_pendingData = other.getData();
		_status = other.getStatus();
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
		_sin = (sockaddr_in){
			.sin_family = AF_INET,
			.sin_port = htons(_port),
			.sin_addr = {
				.s_addr = htonl(_address)
			}
		};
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

void			Client::setStatus(client_status status)
{
	if (status < 0)
		return ;
	_status = status;
	return ;
}

const std::string	&Client::getData() const
{
	return (_pendingData);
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
