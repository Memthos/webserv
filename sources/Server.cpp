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
		std::cerr << "Server: failed to generate socket: "  << strerror(errno) << std::endl;
		return (-1);
	}
	return (_socket);
}

int	Server::BindSocket()
{
	if (0 != bind(_socket, (struct sockaddr *)&_sin, sizeof(_sin)))
	{
		std::cerr << "Server: failed to bind socket to " << iptos(_address) << " on port " << _port << ": " << strerror(errno) << std::endl;
		return (1);
	}
	return (0);
}

int	Server::Listen()
{
	if (0 != listen(_socket, 1))
	{
		std::cerr << "Server: failed to listen: " << strerror(errno) << std::endl;
		return (1);
	}
	std::cout << "Server(" << iptos(_address) <<") is now listening on port: " << _port << std::endl;
	return (0);
}

int	Server::Run()
{
	while (true)
	{
		int					client_socket;
		struct sockaddr_in	client_sin;
		unsigned int		client_sin_size = sizeof(client_sin);

		client_socket = accept(_socket, (struct sockaddr *)&client_sin, &client_sin_size);
		if (-1 == client_socket)
		{
			std::cout << "Server: failed to accept new client: " << strerror(errno) << std::endl;
			return (1);
		}
		Client	client(client_socket, client_sin);
		std::cout << client << std::endl;

		int			received;
		std::string	data;
		while (true)
		{
			received = Receive(client, data);
			if (received <= 0)
				break;
			if (received)
			{
				std::cout << data << std::endl;
				if (0 == data.compare("stop\n"))
					break;
				if (0 == data.compare("exit\n"))
					return (0);
			}
		}
		std::cout << "\nConnection with\n" << client << "\nhas been shutdown.\n" << std::endl;
		close(client_socket);
	}
	return (0);
}

int	Server::Send(const std::string &data) const
{
	ssize_t	sent_size;

	sent_size = send(_socket, reinterpret_cast<char*>(htons(data.length())), sizeof(short int), 0);
	if (sent_size != sizeof(short int))
		return (1);
	sent_size = send(_socket, data.c_str(), data.length(), 0);
	if (sent_size < 0 || (size_t)sent_size != data.length())
		return (1);
	return (0);
}

int	Server::Receive(const Client &client, std::string &data) const
{
	unsigned short int	expected_size;
	int	pending = recv(client.getSocket(), &expected_size, sizeof(short int), 0);
	if (pending < 0)
	{
		std::cout << "Server: failed to receive data: " << strerror(errno) << std::endl;
		return (-1);
	}
	if (0 == pending)
		return (0);
	if (pending != sizeof(short int))
	{
		std::cout << "Server: received wrong amount of byte" << std::endl;
		return (-1);
	}

	expected_size = ntohs(expected_size);
	std::cout << "Waiting to receive " << expected_size << " bytes" << std::endl;
	data.clear();
	data.resize(expected_size);
	
	int	received_size = 0;
	while (received_size < expected_size)
	{
		int tmp = recv(client.getSocket(), (void *)(data.c_str() + received_size), expected_size - received_size, 0);
		if (tmp < 0)
		{
			std::cout << "Server: failed to receive data: " << strerror(errno) << std::endl;
			data.clear();
			return (-1);
		}
		if (0 == tmp)
			return (0);
		received_size += tmp;
	}
	return (received_size);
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
