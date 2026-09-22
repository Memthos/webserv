#include "Server.hpp"

Server::Server(const std::string &config_name)
{
	if (config_name != "default")
	{
		try
		{
			_config = s_config(config_name);
		}
		catch (std::exception &e)
		{
			std::cout << e.what() << std::endl;
		}
	}
	_socket = INVALID_SOCKET;
	_address = _config.address; _port = _config.port;
	_sin = (sockaddr_in){
		.sin_family = AF_INET,
		.sin_port = htons(_port),
		.sin_addr = {
			.s_addr = htonl(_address)
		}
	};
	Start();
	return ;
}

Server::~Server() {}

int	Server::Start()
{
	if (INVALID_SOCKET != _socket)
		return (0);
	if (0 != std::signal(SIGINT, SIG_IGN))
		return (1);
	if (0 != std::signal(SIGQUIT, SIG_IGN))
		return (1);

	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == _socket)
	{
		SERVER_ERROR("failed to generate socket");
		return (1);
	}
	_clientFds.push_back((pollfd){_socket, POLLIN, 0});

	int	enable = 1;
	if (0 != setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
	{
		SERVER_ERROR("failed to set socket opt");
		return (1);
	}

	if (0 != bind(_socket, (sockaddr *)&_sin, sizeof(_sin)))
	{
		SERVER_ERROR("failed to bind socket to " << iptos(_address) << " on port " << _port);
		return (1);
	}

	if (0 != listen(_socket, 1))
	{
		SERVER_ERROR("failed to listen");
		return (1);
	}
	std::cout << "Server(" << iptos(_address) <<") is now listening on port: " << _port << std::endl;
	return (0);
}

void	Server::Stop()
{
	std::vector<pollfd>::iterator clientFdsIt = _clientFds.begin() + 1;
	while (clientFdsIt != _clientFds.end())
	{
		close(clientFdsIt->fd);
		clientFdsIt->fd = INVALID_SOCKET;
	}
	_clientFds.clear();
	_clients.clear();
	if (INVALID_SOCKET != _socket)
		close(_socket);
	_socket = INVALID_SOCKET;
	return ;
}

int	Server::Run()
{
	bool	newClientAccepted = false;

	if (INVALID_SOCKET == _socket)
		return (1);
	while (true)
	{
		int	polled = poll(_clientFds.data(), _clientFds.size(), 10);
		if (polled < 0)
		{
			SERVER_ERROR("failed to poll _clients");
			continue;
		}
		if (0 == polled)
			continue;
		if (_clientFds[0].revents & POLLIN && !newClientAccepted)
		{
			int			client_socket;
			sockaddr_in	client_sin;
			uint32		client_sin_size = sizeof(client_sin);
			
			Client	newClient;
			client_socket = accept(_socket, (sockaddr *)&client_sin, &client_sin_size);
			if (INVALID_SOCKET == client_socket)
			{
				SERVER_ERROR("failed to accept new client");
				return (1);
			}

			newClient = Client(client_socket, client_sin);
			std::cout << "Server: " << newClient << " connected" << std::endl;
			_clients[newClient.getSocket()] = newClient;

			pollfd client_pollfd;
			client_pollfd.fd = newClient.getSocket();
			client_pollfd.events = POLLIN | POLLOUT;
			_clientFds.push_back(client_pollfd);
			newClientAccepted = true;
			continue;
		}

		newClientAccepted = false;
		if (_clients.empty())
			continue;

		std::vector<pollfd>::iterator polledIt = _clientFds.begin() + 1;
		while (polledIt != _clientFds.end())
		{
			const std::map<int, Client>::iterator clientIt = _clients.find(polledIt->fd);

			if (clientIt == _clients.end())
			{
				polledIt = _clientFds.erase(polledIt);
				continue;
			}

			const Client	curClient(clientIt->second);
			bool			disconnected = false;

			if (polledIt->revents & POLLERR)
			{
				socklen_t	err;
				uint32		errsize = sizeof(err);

				if (getsockopt(curClient.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
					SERVER_ERROR("failed to retrieve error for " << curClient);
				else
					SERVER_ERROR("an error occurred");
				disconnected = true;
			}
			if (polledIt->revents & (POLLHUP | POLLNVAL))
			{
				disconnected = true;
			}
			if (polledIt->revents & POLLIN)
			{
				char	buf[BUFFER_SIZE] = {0};

				int	received = recv(curClient.getSocket(), buf, BUFFER_SIZE - 1, 0);
				if (INVALID_SOCKET == received)
				{
					SERVER_ERROR("failed to receive data from " << curClient);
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
							SERVER_ERROR("failed to send response to: " << curClient);
							disconnected = true;
						}
					}
				}
			}
			if (disconnected)
			{
				std::cout << "Server: " << curClient << " disconnected" << std::endl;
				close(curClient.getSocket());
				polledIt = _clientFds.erase(polledIt);
				_clients.erase(clientIt);
				continue;
			}
			++polledIt;
		}
	}
	return (0);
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

