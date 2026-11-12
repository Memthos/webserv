#include <signal.h>
#include <sstream>

#include "Server.hpp"
#include "Signal.hpp"
#include "utils.hpp"

server_status	Server::_status = SERV_HEALTHY;

Server::Server(const std::string &config_name)
{
	if (config_name != "default")
		Parser(config_name);
	_socket = INVALID_SOCKET;
	_address = _config.address; _port = _config.port;
	_sin = (sockaddr_in){
		.sin_family = AF_INET,
		.sin_port = htons(_port),
		.sin_addr = {
			.s_addr = htonl(_address)
		},
		.sin_zero = {0}
	};
	_lastReceivedBytes = 0;
	try
	{
		Start();
	}
	catch (const std::exception &e)
	{
		Stop();
		throw ServerErrorException(e.what());
	}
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
		_lastReceivedBytes = other._lastReceivedBytes;
	}
	return ;
}

Server::~Server()
{
	Stop();
	return ;
}

void	Server::Start()
{
	if (INVALID_SOCKET != _socket)
		throw ServerErrorException("socket is already set");

	Signal	sigInt(SIGINT);
	Signal	sigQuit(SIGQUIT);
	Signal	sigTerm(SIGTERM);
	Signal	sigPipe(SIGPIPE);

	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == _socket || 1)
		throw ServerErrorException("failed to generate socket");
	_pollfds.push_back((pollfd){_socket, POLLIN, 0});

	int	enable = 1;
	if (0 != setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
		throw ServerErrorException("failed to set socket opt");

	if (0 != bind(_socket, (sockaddr *)&_sin, sizeof(_sin)))
		throw ServerErrorException(std::string("failed to bind socket to ").append(iptos(_address)).append(" on port ").append(to_string(_port)));

	if (0 != listen(_socket, 1))
		throw ServerErrorException("failed to listen");
}

void	Server::Stop()
{
	while (updateCgis());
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

void	Server::Run()
{
	bool	newClientAccepted = false;
	bool	updated = true;

	if (INVALID_SOCKET == _socket)
		throw ServerErrorException("invalid socket");
	while (SERV_HEALTHY == _status)
	{
		if (updated)
		{
			// std::cout << *this << std::endl;
			updated = false;
		}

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

		updateCgis();
		if (_clients.empty())
			continue;

		std::vector<pollfd>::iterator pollfdIt = _pollfds.begin() + 1;
		while (pollfdIt < _pollfds.end())
		{
			const std::map<int, Client>::iterator clientIt = _clients.find(pollfdIt->fd);

			if (clientIt == _clients.end())
			{
				pollfdIt = _pollfds.erase(pollfdIt);
				continue;
			}

			Client	&curClient(clientIt->second);

			if (pollfdIt->revents & POLLERR)
			{
				socklen_t	err;
				uint32		errsize = sizeof(err);

				if (getsockopt(curClient.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
					SERVER_ERROR("failed to retrieve error for " << curClient);
				else
					SERVER_ERROR("an error occurred");
				curClient.setStatus(CLIENT_DISCONNECTED);
			}
			if (pollfdIt->revents & (POLLHUP | POLLNVAL))
			{
				curClient.setStatus(CLIENT_DISCONNECTED);
			}
			if (pollfdIt->revents & POLLIN && Receive(curClient))
			{
				Request	clientRequest(curClient, *this);
				curClient.clearData();
				clientRequest.exec();
			}
			if (CLIENT_DISCONNECTED == curClient.getStatus())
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
	}
	return ;
}

status	Server::AcceptClient()
{
	int			socket;
	sockaddr_in	sin;
	uint32		size = sizeof(sin);

	socket = accept(_socket, (sockaddr *)&sin, &size);
	if (INVALID_SOCKET == socket)
	{
		SERVER_ERROR("failed to accept new client");
		return (FAILURE);
	}

	Client newClient(socket, sin);
	std::cout << "Server: " << newClient << " connected" << std::endl;
	_clients[newClient.getSocket()] = newClient;

	pollfd client_pollfd;
	client_pollfd.fd = newClient.getSocket();
	client_pollfd.events = POLLIN | POLLOUT;
	_pollfds.push_back(client_pollfd);
	return (SUCCESS);
}

size_t	Server::updateCgis()
{
	if (_cgis.empty())
		return (0);

	std::map<int, Cgi>::iterator cgiIt = _cgis.begin();
	while (cgiIt != _cgis.end())
	{
		const time_t	curTime = time(NULL);
		const Cgi		curCgi(cgiIt->second);

		if (curTime > curCgi.getStartTime() + curCgi.timeout)
		{
			if (INVALID_PID == kill(curCgi.getPid(), SIGTERM))
				SERVER_ERROR("Failed to kill" << curCgi);
			std::cout << "Server: " << curCgi << " timedout" << std::endl;

			std::map<int, Cgi>::iterator nextIt = cgiIt;
			++nextIt;
			_cgis.erase(cgiIt);
			cgiIt = nextIt;
			continue;
		}
		++cgiIt;
	}
	return (_cgis.size());
}

bool	Server::FinishedReceiveHeader(const std::string str)
{
	std::stringstream	ss(str);
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (curLine == "\r")
			return (true);
	}
	return (false);
}

bool	Server::Receive(Client &client)
{
	std::string	data(BUFFER_SIZE, '\0');

	_lastReceivedBytes = recv(client.getSocket(), (void *)data.c_str(), BUFFER_SIZE, 0);
	if (INVALID_SOCKET == _lastReceivedBytes)
	{
		SERVER_ERROR("failed to receive data from " << client);
		client.setStatus(CLIENT_DISCONNECTED);
		return (false);
	}
	if (0 == _lastReceivedBytes)
	{
		client.setStatus(CLIENT_DISCONNECTED);
		return (false);
	}
	client.addData(data);

	if (_lastReceivedBytes < BUFFER_SIZE || FinishedReceiveHeader(client.getData()))
		return (true);
	return (false);
}

void	Server::Send(const Client &client, const std::string &data) const
{
	size_t	total = 0;

	if (INVALID_SOCKET == client.getSocket())
		throw ServerErrorException("cannot send data to client: invalid socket");
	if (data.empty())
		return ;
	while ((size_t)total < data.length())
	{
		std::string	data_to_send = data.substr(total);

		ssize_t	sent = send(client.getSocket(), data_to_send.c_str(), data_to_send.length(), 0);
		if (INVALID_SOCKET == sent)
			throw ServerErrorException("failed to send data to client");
		if (0 == sent)
			break;
		total += sent;
	}
	return ;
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

const t_config	&Server::getConfig() const
{
	return (_config);
}

server_status	Server::getStatus()
{
	return (_status);
}

ssize_t			Server::getLastReceivedBytes() const
{
	return (_lastReceivedBytes);
}

void	Server::setStatus(server_status status)
{
	if (status < 0)
		return ;
	_status = status;
	return ;
}

Server::ServerErrorException::ServerErrorException(const std::string error) : _error_msg(std::string("Server: ").append(error)) {}

Server::ServerErrorException::~ServerErrorException() throw() {}

const char	*Server::ServerErrorException::what() const throw()
{
	return (_error_msg.c_str());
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
