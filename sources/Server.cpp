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
	_pfds_cgi_count = 0;
	_pfds_cgi_erase_count = 0;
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
		_pfds = other._pfds;
		_pfds_erase_queue = other._pfds_erase_queue;
		_pfds_client_queue = other._pfds_client_queue;
		_pfds_cgi_queue = other._pfds_cgi_queue;
		_pfds_cgi_count = other._pfds_cgi_count;
		_pfds_cgi_erase_count = other._pfds_cgi_erase_count;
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
	_pfds.push_back((pollfd){_socket, POLLIN, 0});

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
	for (std::vector<CGI>::iterator	cgi_it = _cgis.begin(); cgi_it != _cgis.end(); ++cgi_it)
	{
		if (INVALID_PID != cgi_it->getPid())
			if (INVALID_PID == kill(cgi_it->getPid(), SIGTERM))
				ERROR("Failed to kill " << *cgi_it);
	}
	for (std::vector<pollfd>::iterator	pfds_it = _pfds.begin(); pfds_it != _pfds.end(); ++pfds_it)
	{
		if (pfds_it->fd != INVALID_FD)
			close(pfds_it->fd);
		pfds_it->fd = INVALID_FD;
	}
	_pfds_client_queue.clear();
	_pfds_cgi_queue.clear();
	_pfds.clear();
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

	loadQueues();
	int	polled = poll(_pfds.data(), _pfds.size(), 0);
	if (polled < 0)
		throw Exception("failed to poll clients");
	if (0 == polled)
		return ;
	if (_pfds[0].revents & POLLIN)
		AcceptClient();
	updateCGIs();
	updateClients();
	eraseQueues();
	return ;
}

void	Server::updateCGIs()
{
	if (_cgis.empty())
	return ;
for (size_t index = 0; index < _cgis.size(); ++ index)
{
		std::vector<pollfd>::iterator	it = getCgiPollfd(_cgis[index]);

		if (_pfds.end() == it)
			continue;
		_cgis[index].setInputAvailability(false);
		if (it->revents & POLLOUT)
			_cgis[index].setInputAvailability(true);
		_cgis[index].setOutputAvailability(false);
		if ((it + 1)->revents & POLLIN)
			_cgis[index].setOutputAvailability(true);
		_cgis[index].update();
		if (_cgis[index].getStateExited() || _cgis[index].getStateTimedOut())
		{
			_pfds_erase_queue.push_back(it - _pfds.begin());
			_pfds_erase_queue.push_back((it + 1) - _pfds.begin());
			++_pfds_cgi_erase_count;
		}
	}
	return ;
}

static bool	IsCgiBodyEmpty(const std::string &body)
{
	std::string	data(body);

	if (true == data.empty())
		return (true);

	std::stringstream	ss(data);
	std::string			curLine = data.substr(0, data.find('\n'));

	if (curLine.find('\r') == std::string::npos || curLine.find(": ") == std::string::npos)
		return (false);

	while (std::getline(ss, curLine))
	{
		data.erase(0, data.find('\n') + 1);

		if (0 == curLine.compare("\r"))
			break ;

		if (curLine[curLine.length() - 1] != '\r' || curLine.find(": ") == std::string::npos || curLine.find(" ") < curLine.find(":"))
			break ;
	}
	return (data.empty());
}

void	Server::updateClients()
{
	if (_clients.empty())
		return ;

	size_t	index = (_pfds_cgi_count * 2) + 1;
	while (_pfds.begin() + index < _pfds.end())
	{
		const std::map<int, Client>::iterator	clientIt = _clients.find((_pfds.begin() + index)->fd);
		if (clientIt == _clients.end())
		{
			_pfds_erase_queue.push_back(index);
			++index;
			continue;
		}

		Client	&client(clientIt->second);
		if (true == client.getRequest().GetCreatedCgi())
		{
			size_t		index;

			for (index = 0; index < _cgis.size(); ++index)
				if (_cgis[index].getPid() == client.getRequest().GetCgiPid())
					break;
			if (index < _cgis.size())
			{
				CGI	&cgi = _cgis[index];

				if (false == cgi.getIsExecuting())
				{
					if (true == cgi.sendData(client.getRequest().GetRequestInBody()))
						cgi.setIsExecuting(true);
				}
				if (true == cgi.getStateTimedOut())
				{
					client.getRequest().SendRequest(504);
					client.getRequest().SetCreatedCgi(false);
					_cgis.erase(_cgis.begin() + index);
				}
				else if (true == cgi.getStateExited())
				{
					std::string	cgi_data = cgi.getPendingData();

					if (true == IsCgiBodyEmpty(cgi_data))
						client.getRequest().SendRequest(502);
					else if (cgi.getExitStatus() != 0)
						client.getRequest().SendRequest(500);
					else
						client.getRequest().SendRequest(200, cgi_data);

					client.getRequest().SetCreatedCgi(false);
					_cgis.erase(_cgis.begin() + index);
				}
			}
		}
		if (_pfds[index].revents & POLLERR)
		{
			socklen_t	err;
			uint32_t	errsize = sizeof(err);

			if (getsockopt(client.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
				ERROR("failed to retrieve error for " << client);
			else
				std::cerr << __FILE__"(l:" << __LINE__ << "): " << "client returned an error: " << strerror(err) << std::endl;
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (_pfds[index].revents & (POLLHUP | POLLNVAL))
		{
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (_pfds[index].revents & POLLIN)
			Receive(client);
		if (_pfds[index].revents & POLLOUT && FinishedReceiveHeader(client.getData()))
		{
			Request	clientRequest(client, *this);
			client.setRequest(clientRequest);

			client.clearData();
			client.getRequest().exec();
			client.resetStartTime();
		}
		if (time(NULL) > client.getStartTime() + client.getTimeout())
		{
			if (false == client.getData().empty())
			{
				Request	req(client, *this);
				req.SetCloseConnection(true);
				req.SendRequest(408);
			}
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (CLIENT_DISCONNECTED == client.getStatus() && false == client.getRequest().GetCreatedCgi())
		{
			_pfds_erase_queue.push_back(index);
			close(client.getSocket());
			_clients.erase(clientIt);
			// std::cout << *this << std::endl;
		}
		++index;
	}
	return ;
}

void	Server::AcceptClient()
{
	int			socket;
	sockaddr_in	sin;
	uint32_t	size = sizeof(sin);

	socket = accept(_socket, (sockaddr *)&sin, &size);
	if (INVALID_SOCKET == socket)
		throw Exception("failed to accept new client");

	Client	new_client(socket, sin);
	// std::cout << "Server: " << new_client << " connected" << std::endl;
	_clients[new_client.getSocket()] = new_client;

	pollfd	cpfd = {new_client.getSocket(), POLLIN | POLLOUT, 0};
	_pfds_client_queue.push_back(cpfd);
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
	_pfds_cgi_queue.push_back(ipfd);
	_pfds_cgi_queue.push_back(opfd);
	++_pfds_cgi_count;
	// std::cout << "Server: " << cgi << " added" << std::endl;
	return (cgi.getPid());
}

void	Server::loadQueues()
{
	if (!_pfds_client_queue.empty())
		_pfds.insert(_pfds.end(), _pfds_client_queue.begin(), _pfds_client_queue.end());
	if (!_pfds_cgi_queue.empty())
		_pfds.insert(_pfds.begin() + 1, _pfds_cgi_queue.begin(), _pfds_cgi_queue.end());
	if (_pfds_client_queue.size() || _pfds_cgi_queue.size())
	{
		std::cout << "LOAD CLIENT: " << _pfds_client_queue << std::endl;
		std::cout << "LOAD CGI: " << _pfds_cgi_queue << std::endl;
		std::cout << *this << std::endl;
	}
	_pfds_client_queue.clear();
	_pfds_cgi_queue.clear();
	return ;
}

void	Server::eraseQueues()
{
	if (_pfds_erase_queue.empty())
		return ;
	for (size_t index = 0; index < _pfds_erase_queue.size(); ++index)
	{
		// std::cout << index << ": " << _pfds_erase_queue[index] << std::endl;
		std::vector<pollfd>::iterator it = _pfds.begin() + _pfds_erase_queue[index] - index;
		_pfds.erase(it);
	}
	if (_pfds_erase_queue.size())
	{
		std::cout << "ERASE: " << _pfds_erase_queue << std::endl;
		std::cout << *this << std::endl;
	}
	_pfds_cgi_count -= _pfds_cgi_erase_count;
	_pfds_cgi_erase_count = 0;
	_pfds_erase_queue.clear();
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

const std::vector<pollfd>	&Server::getPollfds() const
{
	return (_pfds);
}

const t_config	&Server::getConfig() const
{
	return (_config);
}

ssize_t	Server::getLastReceivedBytes() const
{
	return (_lastReceivedBytes);
}

std::vector<pollfd>::iterator	Server::getCgiPollfd(const CGI &cgi)
{
	std::vector<pollfd>::iterator	it = _pfds.begin() + 1;
	for (;it < _pfds.end(); ++it)
	{
		if (it->fd == cgi.getInputfd() && (it + 1)->fd == cgi.getOutputfd())
			return (it);
	}
	return (_pfds.end());
}

std::ostream	&operator<<(std::ostream &os, const Server &serv)
{
	os << "\nServer Status:\n{\nsocket: " << serv.getSocket()
	<< "\naddress: " << iptos(serv.getAddress())
	<< "\nport: " << serv.getPort()
	<< "\nclients:\n" << serv.getClients()
	<< "\ncgis:\n" << serv.getCGIs()
	<< "\npfds:\n" << serv.getPollfds() << "\n}\n";
	return (os);
}
