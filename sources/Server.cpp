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
		_pollfds_client = other._pollfds_client;
		_pollfds_cgi = other._pollfds_cgi;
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

	int	enable = 1;
	if (0 != setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
		throw Exception("failed to set socket opt");

	if (0 != bind(_socket, (sockaddr *)&_sin, sizeof(_sin)))
		throw Exception("failed to bind socket");

	if (0 != listen(_socket, 1))
		throw Exception("failed to listen");
	return ;
}

void	Server::Stop()
{
	std::vector<CGI>::iterator	cgiIt = _cgis.begin();
	while (cgiIt != _cgis.end())
	{
		if (INVALID_PID != cgiIt->getPid())
			if (INVALID_PID == kill(cgiIt->getPid(), SIGTERM))
				ERROR("Failed to kill" << *cgiIt);
		++cgiIt;
	}
	std::vector<pollfd>::iterator	pollfdIt = _pollfds_client.begin();
	for (; pollfdIt != _pollfds_client.end(); ++pollfdIt)
	{
		if (pollfdIt->fd != INVALID_FD)
			close(pollfdIt->fd);
		pollfdIt->fd = INVALID_FD;
	}
	for (pollfdIt = _pollfds_cgi.begin(); pollfdIt != _pollfds_cgi.end(); ++pollfdIt)
	{
		if (pollfdIt->fd != INVALID_FD)
			close(pollfdIt->fd);
		pollfdIt->fd = INVALID_FD;
	}
	if (INVALID_SOCKET != _socket)
		close(_socket);
	_pollfds_client.clear();
	_pollfds_cgi.clear();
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

	std::vector<pollfd>	pollfds;
	pollfds.push_back((pollfd){_socket, POLLIN, 0});
	pollfds.insert(pollfds.end(), _pollfds_cgi.begin(), _pollfds_cgi.end());
	pollfds.insert(pollfds.end(), _pollfds_client.begin(), _pollfds_client.end());

	int	polled = poll(pollfds.data(), pollfds.size(), 0);
	if (polled < 0)
		throw Exception("failed to poll clients");
	if (0 == polled)
		return ;

	size_t	cgi_old_size = _pollfds_cgi.size();
	_pollfds_cgi.clear();
	_pollfds_cgi.insert(_pollfds_cgi.begin(), pollfds.begin() + 1, pollfds.begin() + cgi_old_size + 1);
	_pollfds_client.clear();
	_pollfds_client.insert(_pollfds_client.begin(), pollfds.begin() + cgi_old_size + 1, pollfds.end());
	if (pollfds[0].revents & POLLIN)
	{
		AcceptClient();
		return ;
	}
	updateCGIs();
	updateClients();
	return ;
}

void	Server::updateCGIs()
{
	size_t				index = 0;
	std::vector<size_t>	erase_needed;

	if (_cgis.empty())
		return ;
	while (index < _cgis.size())
	{
		_cgis[index].setInputAvailability(false);
		if (_pollfds_cgi[index * 2].revents & POLLOUT)
			_cgis[index].setInputAvailability(true);
		_cgis[index].setOutputAvailability(false);
		if (_pollfds_cgi[index * 2 + 1].revents & POLLIN)
			_cgis[index].setOutputAvailability(true);
		_cgis[index].update();
		if (_cgis[index].getStateExited() || _cgis[index].getStateTimedOut())
		{
			erase_needed.push_back(index * 2);
			erase_needed.push_back(index * 2 + 1);
		}
		++index;
	}
	for (size_t index = 0; index < erase_needed.size(); ++index)
		_pollfds_cgi.erase(_pollfds_cgi.begin() + erase_needed[index] - index);
	if (erase_needed.size())
		std::cout << *this << std::endl;
	return ;
}

void	Server::updateClients()
{
	if (_clients.empty())
		return ;

	std::vector<pollfd>::iterator	client_pfd_it = _pollfds_client.begin();
	while (client_pfd_it < _pollfds_client.end())
	{
		const std::map<int, Client>::iterator	clientIt = _clients.find(client_pfd_it->fd);
		if (clientIt == _clients.end())
		{
			client_pfd_it = _pollfds_client.erase(client_pfd_it);
			continue;
		}

		Client	&client(clientIt->second);
		if (true == client.getRequest().GetCreatedCgi())
		{
			size_t		index;
			std::string	cgi_data;

			for (index = 0; index < _cgis.size(); ++index)
				if (_cgis[index].getPid() == client.getRequest().GetCgiPid())
					break;
			if (index < _cgis.size())
			{
				CGI	&cgi = _cgis[index];
				cgi.sendData(client.getRequest().GetRequestInBody());
				cgi.receiveData(cgi_data);
				client.getRequest().SetRequestOutBody(cgi_data);
			}
		}
		if (client_pfd_it->revents & POLLERR)
		{
			socklen_t	err;
			uint32_t	errsize = sizeof(err);

			if (getsockopt(client.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
				ERROR("failed to retrieve error for " << client);
			else
				std::cerr << __FILE__"(l:" << __LINE__ << "): " << "client returned an error: " << strerror(err) << std::endl;
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (client_pfd_it->revents & (POLLHUP | POLLNVAL))
		{
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (client_pfd_it->revents & POLLIN)
			Receive(client);
		if (client_pfd_it->revents & POLLOUT && FinishedReceiveHeader(client.getData()))
		{
			Request	clientRequest(client, *this);
			client.setRequest(clientRequest);

			client.clearData();
			client.resetStartTime();
			clientRequest.exec();
		}
		if (time(NULL) > client.getStartTime() + client.getTimeout())
		{
			Request	req(client, *this);
			req.SetCloseConnection(true);
			req.SendRequest(408);
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (CLIENT_DISCONNECTED == client.getStatus())
		{
			std::cout << "Server: " << client << " disconnected" << std::endl;
			close(client.getSocket());
			client_pfd_it = _pollfds_client.erase(client_pfd_it);
			_clients.erase(clientIt);
			std::cout << *this << std::endl;
			continue;
		}
		++client_pfd_it;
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
	std::cout << "Server: " << newClient << " connected" << std::endl;
	_clients[newClient.getSocket()] = newClient;

	pollfd	cpfd = {newClient.getSocket(), POLLIN | POLLOUT, 0};
	_pollfds_client.push_back(cpfd);
	std::cout << *this << std::endl;
	return ;
}

pid_t	Server::addCGI(time_t timeout, char *const *cgiArgs, char *const *cgiEnvp)
{
	CGI	tmp(*this, timeout);
	_cgis.push_back(tmp);
	CGI	&cgi = _cgis.back();
	cgi.exec(cgiArgs, cgiEnvp);

	pollfd	ipfd = {cgi.getInputfd(), POLLOUT, 0};
	pollfd	opfd = {cgi.getOutputfd(), POLLIN, 0};
	_pollfds_cgi.push_back(ipfd);
	_pollfds_cgi.push_back(opfd);
	std::cout << "CGI added" << std::endl;
	std::cout << *this << std::endl;
	return (cgi.getPid());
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

const std::vector<pollfd>	&Server::getPollfdClient() const
{
	return (_pollfds_client);
}

const std::vector<pollfd>	&Server::getPollfdCGI() const
{
	return (_pollfds_cgi);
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
	os << "\nServer Status:\n{\nsocket: " << serv.getSocket()
	<< "\naddress: " << iptos(serv.getAddress())
	<< "\nport: " << serv.getPort()
	<< "\nclients:\n" << serv.getClients()
	<< "\ncgis:\n" << serv.getCGIs()
	<< "\nclients fds:\n" << serv.getPollfdClient()
	<< "\nCGIs fds:\n" << serv.getPollfdCGI() << "\n}\n";
	return (os);
}
