#include <signal.h>
#include <sstream>

#include "Server.hpp"
#include "Parser.hpp"
#include "Request.hpp"
#include "Signal.hpp"
#include "utils.hpp"
#include "Exception.hpp"
#include "Manager.hpp"

Server::Server(t_config &config) : _config(config)
{
	_socket = INVALID_SOCKET;
	_address = getConfig().host.GetValue(); _port = getConfig().listen.GetValue();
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
		throw Exception(e.what());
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

Server::~Server() {}

void	Server::Start()
{
	if (INVALID_SOCKET != _socket)
		throw Exception("socket is already set");

	Signal	sigInt(SIGINT, Signal::sigHandler);
	Signal	sigQuit(SIGQUIT, Signal::sigHandler);
	Signal	sigTerm(SIGTERM, Signal::sigHandler);
	Signal	sigPipe(SIGPIPE, Signal::sigHandler);

	_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == _socket)
		throw Exception("failed to generate socket");
	_pollfds.push_back((pollfd){_socket, POLLIN, 0});

	int	enable = 1;
	if (0 != setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
		throw Exception("failed to set socket opt");

	if (0 != bind(_socket, (sockaddr *)&_sin, sizeof(_sin)))
		throw Exception("failed to bind socket");

	if (0 != listen(_socket, 1))
		throw Exception("failed to listen");
}

void	Server::Stop()
{
	std::vector<CGI>::iterator	cgiIt = _cgis.begin();
	while (cgiIt != _cgis.end())
	{
		// if (INVALID_PID == kill(cgiIt->getPid(), SIGTERM))
		// 	ERROR("Failed to kill" << *cgiIt);
		++cgiIt;
	}
	for (std::vector<pollfd>::iterator pollfdIt = _pollfds.begin(); pollfdIt != _pollfds.end(); ++pollfdIt)
	{
		// if (pollfdIt->fd != -1)
		// 	close(pollfdIt->fd);
		pollfdIt->fd = INVALID_SOCKET;
	}
	_pollfds.clear();
	_clients.clear();
	_cgis.clear();
	return ;
}

void	Server::update()
{
	if (Manager::stopRequested)
		return ;
	if (INVALID_SOCKET == _socket)
		throw Exception("invalid socket");

	int	polled = poll(_pollfds.data(), _pollfds.size(), 10);
	if (polled < 0)
		throw Exception("failed to poll clients");
	if (0 == polled)
		return ;
	if (_pollfds[0].revents & POLLIN)
	{
		AcceptClient();
		return ;
	}
	updateCGIs();
	if (_clients.empty())
		return ;
	std::vector<pollfd>::iterator pollfdIt = _pollfds.begin() + _cgis.size() + 1;
	while (pollfdIt < _pollfds.end())
	{
		const std::map<int, Client>::iterator clientIt = _clients.find(pollfdIt->fd);

		if (clientIt == _clients.end())
		{
			pollfdIt = _pollfds.erase(pollfdIt);
			continue;
		}

		Client	&curClient(clientIt->second);

		if (true == curClient.getRequest().GetCreatedCgi())
		{
			size_t		index;
			std::string	cgi_data;

			for (index = 0; index < _cgis.size(); ++index)
				if (_cgis[index].getPid() == curClient.getRequest().GetCgiPid())
					break;
			if (index < _cgis.size())
			{
				CGI	&cgi = _cgis[index];
				cgi.sendData(curClient.getRequest().GetRequestInBody());
				cgi.receiveData(cgi_data);
				curClient.getRequest().SetRequestOutBody(cgi_data);
			}
		}
		if (pollfdIt->revents & POLLERR)
		{
			socklen_t	err;
			uint32_t		errsize = sizeof(err);

			if (getsockopt(curClient.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
				ERROR("failed to retrieve error for " << curClient);
			else
				std::cerr << __FILE__"(l:" << __LINE__ << "): " << "client returned an error: " << strerror(err) << std::endl;
			curClient.setStatus(CLIENT_DISCONNECTED);
		}
		if (pollfdIt->revents & (POLLHUP | POLLNVAL))
		{
			curClient.setStatus(CLIENT_DISCONNECTED);
		}
		if (pollfdIt->revents & POLLIN)
			Receive(curClient);
		if (pollfdIt->revents & POLLOUT && FinishedReceiveHeader(curClient.getData()))
		{
			Request	clientRequest(curClient, *this);
			curClient.setRequest(clientRequest);

			curClient.clearData();
			curClient.resetStartTime();
			clientRequest.exec();
		}
		if (time(NULL) > curClient.getStartTime() + curClient.getTimeout())
		{
			Request	req(curClient, *this);
			req.SetCloseConnection(true);
			req.SendRequest(408);
			curClient.setStatus(CLIENT_DISCONNECTED);
		}
		if (CLIENT_DISCONNECTED == curClient.getStatus())
		{
			// std::cout << "Server: " << curClient << " disconnected" << std::endl;
			close(curClient.getSocket());
			pollfdIt = _pollfds.erase(pollfdIt);
			_clients.erase(clientIt);
			continue;
		}
		++pollfdIt;
	}
	return ;
}

void	Server::AcceptClient()
{
	int			socket;
	sockaddr_in	sin;
	uint32_t		size = sizeof(sin);

	socket = accept(_socket, (sockaddr *)&sin, &size);
	if (INVALID_SOCKET == socket)
		throw Exception("failed to accept new client");

	Client newClient(socket, sin);
	// std::cout << "Server: " << newClient << " connected" << std::endl;
	_clients[newClient.getSocket()] = newClient;

	pollfd client_pollfd;
	client_pollfd.fd = newClient.getSocket();
	client_pollfd.events = POLLIN | POLLOUT;
	_pollfds.push_back(client_pollfd);
	return ;
}

void	Server::updateCGIs()
{
	size_t	index = 0;

	if (_cgis.empty())
		return ;
	while (index < _cgis.size())
	{
		std::vector<pollfd>::iterator	erasePollfdIt = _pollfds.begin() + index * 2 + 1;

		_cgis[index].checkProcess();
		if (_pollfds[index * 2 + 1].revents & POLLOUT)
			_cgis[index].setInputAvailability(true);
		else
			_cgis[index].setInputAvailability(false);
		if (_pollfds[index * 2 + 2].revents & POLLIN)
			_cgis[index].setOutputAvailability(true);
		else
			_cgis[index].setOutputAvailability(false);

		if (time(NULL) > _cgis[index].getStartTime() + _cgis[index].getTimeout())
		{
			if (INVALID_PID == kill(_cgis[index].getPid(), SIGTERM))
				ERROR("Failed to kill" << _cgis[index]);
			std::cout << "Server: " << _cgis[index] << " timedout" << std::endl;

			std::vector<CGI>::iterator		eraseCgiIt = _cgis.begin() + index;
			_cgis.erase(eraseCgiIt);
			_pollfds.erase(erasePollfdIt);
			_pollfds.erase(erasePollfdIt + 1);
			continue;
		}
		if (_cgis[index].getExitStatus() >= 0)
		{
			_pollfds.erase(erasePollfdIt);
			_pollfds.erase(erasePollfdIt + 1);
		}
		++index;
	}
	return ;
}

bool	Server::FinishedReceiveHeader(const std::string &str)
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

void	Server::Receive(Client &client)
{
	std::string	data(BUFFER_SIZE, '\0');

	_lastReceivedBytes = recv(client.getSocket(), (void *)data.c_str(), BUFFER_SIZE, 0);
	if (INVALID_SOCKET == _lastReceivedBytes)
	{
		ERROR("failed to receive data from " << client);
		client.setStatus(CLIENT_DISCONNECTED);
	}
	if (0 == _lastReceivedBytes && false == FinishedReceiveHeader(client.getData()))
	{
		client.setStatus(CLIENT_DISCONNECTED);
	}
	data.resize(_lastReceivedBytes);
	client.addData(data);
}

void	Server::Send(const Client &client, const std::string &data) const
{
	size_t	total = 0;

	if (INVALID_SOCKET == client.getSocket())
		throw Exception("cannot send data to client: invalid socket");
	if (data.empty())
		return ;
	while ((size_t)total < data.length())
	{
		std::string	data_to_send = data.substr(total);

		ssize_t	sent = send(client.getSocket(), data_to_send.c_str(), data_to_send.length(), 0);
		if (INVALID_SOCKET == sent)
			throw Exception("failed to send data to client");
		if (0 == sent)
			break;
		total += sent;
	}
	return ;
}

uint32_t	Server::getAddress() const
{
	return (_address);
}

uint16_t	Server::getPort() const
{
	return (_port);
}

int	Server::getSocket() const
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

const std::vector<CGI>	&Server::getCGIs() const
{
	return (_cgis);
}

pid_t	Server::addCGI(time_t timeout, char *const *cgiArgs, char *const *cgiEnvp)
{
	CGI	tmp(*this, timeout);
	_cgis.push_back(tmp);
	CGI	&cgi = _cgis.back();
	cgi.exec(cgiArgs, cgiEnvp);

	pollfd	ipfd = {cgi.getInputfd(), POLLOUT, 0};
	pollfd	opfd = {cgi.getOutputfd(), POLLIN, 0};
	std::vector<pollfd>::iterator pos = _pollfds.begin() + _cgis.size();
	_pollfds.insert(pos, opfd);
	pos = _pollfds.begin() + _cgis.size();
	_pollfds.insert(pos, ipfd);
	return (cgi.getPid());
}

const std::vector<pollfd>	&Server::getPollfds() const
{
	return (_pollfds);
}

const t_config	&Server::getConfig() const
{
	return (_config);
}

ssize_t	Server::getLastReceivedBytes() const
{
	return (_lastReceivedBytes);
}

std::ostream	&operator<<(std::ostream &os, const Server &serv)
{
	os << "Server Status:\n{\nsocket: " << serv.getSocket()
	<< "\naddress: " << iptos(serv.getAddress())
	<< "\nport: " << serv.getPort()
	<< "\nclients:\n" << serv.getClients()
	<< "\ncgis:\n" << serv.getCGIs()
	<< "\npollfds: " << serv.getPollfds() << "\n};";
	return (os);
}
