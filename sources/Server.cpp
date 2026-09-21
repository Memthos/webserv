#include "Server.hpp"

s_config::s_config()
{
	address = INADDR_ANY;
	port = 0;
	servername = "localhost";
	client_max_body_size = 1024;
}

s_config::s_config(const std::string &config_name)
{
	std::string	line;
	std::ifstream	file(config_name.c_str());

	if (false == file.is_open())
	{
		error = true;
		return ;
	}
	while (std::getline(file, line))
	{
		std::cout << line << std::endl;
	}
}

Server::Server(const std::string &config_name)
{
	(void)config_name;
	// if (config_name != "default")
	// 	config = s_config(config_name);
	_address = 0x7f000001;
	_port = 6969;
	_sin = (struct sockaddr_in){
		.sin_family = AF_INET,
		.sin_port = htons(_port),
		.sin_addr = {
			.s_addr = htonl(_address)
		}
	};
	if (setSignals())
		return ;
	if (INVALID_SOCKET == GenerateSocket())
		return ;
	if (BindSocket())
		return ;
	if (Listen())
		return ;
	return ;
}

Server::~Server()
{
	close(_socket);
}

int	Server::setSignals()
{
	if (0 != std::signal(SIGINT, SIG_IGN))
		return (1);
	if (0 != std::signal(SIGQUIT, SIG_IGN))
		return (1);
	return (0);
}

int	Server::GenerateSocket()
{
	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == _socket)
	{
		std::cerr << "Server(l:" << __LINE__ << "): failed to generate socket: "  << strerror(errno) << std::endl;
		return (-1);
	}
	int	enable = 1;
	if (0 != setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
	{
		std::cout << "Server(l:" << __LINE__ << "): failed to set socket opt: " << strerror(errno) << std::endl;
		return (-1);
	}
	return (_socket);
}

int	Server::BindSocket()
{
	if (0 != bind(_socket, (struct sockaddr *)&_sin, sizeof(_sin)))
	{
		std::cerr << "Server(l:" << __LINE__ << "): failed to bind socket to " << iptos(_address) << " on port " << _port << ": " << strerror(errno) << std::endl;
		return (1);
	}
	return (0);
}

int	Server::Listen()
{
	if (0 != listen(_socket, 1))
	{
		std::cerr << "Server(l:" << __LINE__ << "): failed to listen: " << strerror(errno) << std::endl;
		return (1);
	}
	std::cout << "Server(" << iptos(_address) <<") is now listening on port: " << _port << std::endl;
	return (0);
}

int	Server::Run()
{
	std::map<int, Client>		clients;
	std::vector<struct pollfd>	fds;

	fds.push_back((struct pollfd){_socket, POLLIN, 0});
	while (true)
	{
		int	polled = poll(fds.data(), fds.size(), 10);
		if (polled < 0)
		{
			std::cerr << "Server(l:" << __LINE__ << "): failed to poll clients: " << strerror(errno) << std::endl;
			continue;
		}
		if (0 == polled)
			continue;
		if (fds[0].revents & POLLIN)
		{
			int					client_socket;
			struct sockaddr_in	client_sin;
			uint32				client_sin_size = sizeof(client_sin);

			Client	newClient;
			client_socket = accept(_socket, (struct sockaddr *)&client_sin, &client_sin_size);
			if (INVALID_SOCKET == client_socket)
			{
				std::cout << "Server(l:" << __LINE__ << "): failed to accept new client: " << strerror(errno) << std::endl;
				return (1);
			}

			newClient = Client(client_socket, client_sin);
			std::cout << "Server: " << newClient << " connected" << std::endl;
			clients[newClient.getSocket()] = newClient;

			struct pollfd client_pollfd;
			client_pollfd.fd = newClient.getSocket();
			client_pollfd.events = POLLIN | POLLOUT;
			fds.push_back(client_pollfd);
			continue;
		}

		if (clients.empty())
			continue;

		std::vector<struct pollfd>::iterator polledIt = fds.begin() + 1;
		while (polledIt != fds.end())
		{
			const std::map<int, Client>::iterator clientIt = clients.find(polledIt->fd);

			if (clientIt == clients.end())
			{
				polledIt = fds.erase(polledIt);
				continue;
			}

			const Client	curClient(clientIt->second);
			bool			disconnected = false;

			if (polledIt->revents & POLLERR)
			{
				socklen_t	err;
				uint32		errsize = sizeof(err);

				if (getsockopt(curClient.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
					std::cerr << "Server(l:" << __LINE__ << "): failed to retrieve error for " << curClient << std::endl;
				else
					std::cerr << "Server(l:" << __LINE__ << "): an error occurred : " << strerror(err) << std::endl;
				disconnected = true;
			}
			if (polledIt->revents & (POLLHUP | POLLNVAL))
			{
				std::cout << "Server: connection closed" << std::endl;
				disconnected = true;
			}
			if (polledIt->revents & POLLIN)
			{
				char	buf[BUFFER_SIZE] = {0};

				int	received = recv(curClient.getSocket(), buf, BUFFER_SIZE - 1, 0);
				if (INVALID_SOCKET == received)
				{
					std::cerr << "Server(l:" << __LINE__ << "): failed to receive data from " << curClient << " error: " << strerror(errno) << std::endl;
					disconnected = true;
				}
				if (0 == received)
					disconnected = true;
				if (received > 0)
				{
					std::cout << "Server: " << curClient << " sent:\n{\n" << buf << "\n}" << std::endl;
					if (polledIt->revents & POLLOUT)
					{
						int	sent = send(curClient.getSocket(), buf, strlen(buf), 0);
						if (sent < 0 || 0 == sent)
						{
							std::cerr << "Server(l:" << __LINE__ << "): failed to send response to: " << curClient << std::endl;
							disconnected = true;
						}
					}
				}
			}
			if (disconnected)
			{
				std::cout << "Server: " << curClient << " disconnected" << std::endl;
				close(curClient.getSocket());
				polledIt = fds.erase(polledIt);
				clients.erase(clientIt);
				continue;
			}
			++polledIt;
		}
	}
	return (0);
}

int	Server::Send(const std::string &data) const
{
	ssize_t	sent_size;

	sent_size = send(_socket, reinterpret_cast<char*>(htons(data.length())), sizeof(uint16), 0);
	if (sent_size != sizeof(uint16))
		return (1);
	sent_size = send(_socket, data.c_str(), data.length(), 0);
	if (sent_size < 0 || (size_t)sent_size != data.length())
		return (1);
	return (0);
}

int	Server::Receive(const Client &client, std::string &data) const
{
	uint16	expected_size;
	int	pending = recv(client.getSocket(), &expected_size, sizeof(uint16), 0);
	if (pending < 0)
	{
		std::cout << "Server(l:" << __LINE__ << "): failed to receive data: " << strerror(errno) << std::endl;
		return (-1);
	}
	if (0 == pending)
		return (0);
	if (pending != sizeof(uint16))
	{
		std::cout << "Server(l:" << __LINE__ << "): received wrong amount of byte" << std::endl;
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
			std::cout << "Server(l:" << __LINE__ << "): failed to receive data: " << strerror(errno) << std::endl;
			data.clear();
			return (-1);
		}
		if (0 == tmp)
			return (0);
		received_size += tmp;
	}
	return (received_size);
}

uint32	Server::getAddress() const
{
	return (_address);
}

uint16	Server::getPort() const
{
	return (_port);
}

int					Server::getSocket() const
{
	return (_socket);
}

