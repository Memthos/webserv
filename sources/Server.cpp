#include "Server.hpp"

Server::Server()
{
	_address = INADDR_ANY;
	_port = 0;
	_sin = (struct sockaddr_in){
		.sin_family = AF_INET,
		.sin_port = htons(_port),
		.sin_addr = {
			.s_addr = htonl(_address)
		}
	};
	GenerateSocket();
	BindSocket();
	Listen();
	return ;
}

Server::Server(unsigned int address, unsigned short int port)
{
	_address = address;
	_port = port;
	_sin = (struct sockaddr_in){
		.sin_family = AF_INET,
		.sin_port = htons(_port),
		.sin_addr = {
			.s_addr = htonl(_address)
		}
	};
	GenerateSocket();
	BindSocket();
	Listen();
	return ;
}

Server::~Server()
{
	close(_socket);
}

int	Server::GenerateSocket()
{
	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (-1 == _socket)
	{
		std::cerr << "Server failed to generate its socket: "  << strerror(errno) << std::endl;
		return (-1);
	}
	std::cout << "Server successfully created its socket: " << _socket << std::endl;
	return (_socket);
}

int	Server::BindSocket()
{
	if (0 != bind(_socket, (struct sockaddr *)&_sin, sizeof(_sin)))
	{
		std::cerr << "Server failed to bind its socket: "  << strerror(errno) << std::endl;
		return (1);
	}
	std::cout << "Server successfully bound its socket" << std::endl;
	return (0);
}

int	Server::Listen()
{
	if (0 != listen(_socket, 1))
	{
		std::cerr << "Server failed to listen: " << strerror(errno) << std::endl;
		return (1);
	}
	std::cout << "Server(" << iptos(_address) <<") is now listening on port: " << _port << std::endl;
	return (0);
}

int	Server::Run()
{
	// while (true)
	{
		int					client_socket;
		struct sockaddr_in	client_sin;
		unsigned int		client_sin_size = sizeof(client_sin);

		client_socket = accept(_socket, (struct sockaddr *)&client_sin, &client_sin_size);
		if (-1 == client_socket)
		{
			std::cout << "accept() failed: "  << strerror(errno) << std::endl;
			return (1);
		}
		std::cout << "New connection from: " << iptos(ntohl(client_sin.sin_addr.s_addr)) << " on port: " << ntohs(client_sin.sin_port) << std::endl;
		close(client_socket);
	}
	return (0);
}

unsigned int		Server::getAddress() const
{
	return (_address);
}

unsigned short int	Server::getPort() const
{
	return (_port);
}

int					Server::getSocket() const
{
	return (_socket);
}

// int	enable = 1;
// if (0 != setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
// {
// 	std::cout << strerror(errno) << std::endl;
// 	return (1);
// }
