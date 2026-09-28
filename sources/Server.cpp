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

Server::Server(const Server &other)
{
	if (this != &other)
	{
		_config = other._config;
		_socket = other.getSocket();
		_address = other.getAddress();
		_port = other.getPort();
		_sin = other.getSin();
		_clients = other._clients;
		_cgis = other._cgis;
		_pollfds = other._pollfds;
	}
	return ;
}

Server::~Server()
{
	Stop();
	return ;
}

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
	_pollfds.push_back((pollfd){_socket, POLLIN, 0});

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
	return (0);
}

void	Server::Stop()
{
	for (std::vector<pollfd>::iterator pollfdIt = _pollfds.begin(); pollfdIt != _pollfds.end(); ++pollfdIt)
	{
		close(pollfdIt->fd);
		pollfdIt->fd = INVALID_SOCKET;
	}
	_pollfds.clear();
	_clients.clear();
	_cgis.clear();
	return ;
}

int	Server::Run()
{
	bool	newClientAccepted = false;
	bool	updated = false;

	if (INVALID_SOCKET == _socket)
		return (1);
	std::cout << *this << std::endl;
	while (true)
	{
		int	polled = poll(_pollfds.data(), _pollfds.size(), 10);
		if (polled < 0)
		{
			SERVER_ERROR("failed to poll clients");
			continue;
		}
		if (0 == polled)
			continue;
		if (_pollfds[0].revents & POLLIN && !newClientAccepted)
		{
			if (AcceptClient())
				continue;
			newClientAccepted = true;
			updated = true;
			continue;
		}
		newClientAccepted = false;

		std::vector<pollfd>::iterator pollfdIt = _pollfds.begin() + 1;
		std::map<int, Cgi>::iterator cgisIt = _cgis.begin();
		if (!_cgis.empty())
		{
			while (pollfdIt < _pollfds.end() && cgisIt != _cgis.end())
			{
				const std::map<int, Cgi>::iterator cgiIt = _cgis.find(pollfdIt->fd);

				if (cgiIt == _cgis.end())
				{
					pollfdIt = _pollfds.erase(pollfdIt);
					continue;
				}

				const Cgi	curCgi(cgiIt->second);
				if (pollfdIt->revents & POLLERR)
				{
					SERVER_ERROR("Cgi: an error occurred");
				}
				if (pollfdIt->revents & POLLIN)
				{
					std::cout << "Good ?" << std::endl;
				}
				std::cout << "1" << std::endl;
				++pollfdIt;
				++cgisIt;
			}
		}

		if (_clients.empty())
			continue;

		while (pollfdIt < _pollfds.end())
		{
			const std::map<int, Client>::iterator clientIt = _clients.find(pollfdIt->fd);

			if (clientIt == _clients.end())
			{
				pollfdIt = _pollfds.erase(pollfdIt);
				continue;
			}

			const Client	curClient(clientIt->second);
			bool			disconnected = false;

			if (pollfdIt->revents & POLLERR)
			{
				socklen_t	err;
				uint32		errsize = sizeof(err);

				if (getsockopt(curClient.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
					SERVER_ERROR("failed to retrieve error for " << curClient);
				else
					SERVER_ERROR("an error occurred");
				disconnected = true;
			}
			if (pollfdIt->revents & (POLLHUP | POLLNVAL))
			{
				disconnected = true;
			}
			if (pollfdIt->revents & POLLIN)
			{
				std::string	data = Receive(curClient);
				if (data.empty())
					disconnected = true;
				else
				{
					std::string	subdata = data.substr(0, data.find_first_of("\n\r"));
					
					std::cout << subdata << std::endl;
					if (0 == subdata.compare("stop"))
					{
						return (0);
					}
					if (0 == subdata.compare(0, 8, "cgi-bin/"))
					{
						Cgi	new_cgi(*this, curClient);

						if (INVALID_PID == new_cgi.Exec(subdata))
							return (0);
						_cgis[new_cgi.getPid()] = new_cgi;

						std::vector<pollfd>::iterator	pos = _pollfds.begin() + 1;
						_pollfds.insert(pos, (pollfd){new_cgi.getPid(), POLLIN, 0});
						updated = true;
					}
				}
			}
			if (disconnected)
			{
				std::cout << "Server: " << curClient << " disconnected" << std::endl;
				close(curClient.getSocket());
				pollfdIt = _pollfds.erase(pollfdIt);
				_clients.erase(clientIt);
				updated = true;
				continue;
			}
			++pollfdIt;
		}
		if (updated)
		{
			std::cout << *this << std::endl;
			updated = false;
		}
	}
	return (0);
}

int	Server::AcceptClient()
{
	int			socket;
	sockaddr_in	sin;
	uint32		size = sizeof(sin);
	
	socket = accept(_socket, (sockaddr *)&sin, &size);
	if (INVALID_SOCKET == socket)
	{
		SERVER_ERROR("failed to accept new client");
		return (1);
	}

	Client newClient(socket, sin);
	std::cout << "Server: " << newClient << " connected" << std::endl;
	_clients[newClient.getSocket()] = newClient;

	pollfd client_pollfd;
	client_pollfd.fd = newClient.getSocket();
	client_pollfd.events = POLLIN | POLLOUT;
	_pollfds.push_back(client_pollfd);
	return (0);
}

std::string	Server::Receive(const Client &client)
{
	std::string	data(BUFFER_SIZE, 0);

	int	received = recv(client.getSocket(), (void *)data.c_str(), BUFFER_SIZE - 1, 0);
	if (INVALID_SOCKET == received)
	{
		SERVER_ERROR("failed to receive data from " << client);
		return ("");
	}
	if (0 == received)
		return ("");
	return (data);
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

sockaddr_in	Server::getSin() const
{
	return (_sin);
}

const std::map<int, Client>	&Server::getClients() const
{
	return (_clients);
}

const std::map<int, Cgi>	&Server::getCgis() const
{
	return (_cgis);
}

const std::vector<pollfd>	&Server::getPollfds() const
{
	return (_pollfds);
}

std::ostream	&operator<<(std::ostream &os, const Server &serv)
{
	os << "Server Status:\n{\nsocket: " << serv.getSocket()
	<< "\naddress: " << iptos(serv.getAddress())
	<< "\nport: " << serv.getPort()
	<< "\nclients:\n" << serv.getClients()
	<< "\ncgis:\n" << serv.getCgis()
	<< "\npollfds: " << serv.getPollfds() << "\n};";
	return (os);
}
