#include <sstream>
#include <vector>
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

void	Server::killCGIs()
{
	for (std::map<pid_t, CGI>::iterator	cgi_it = _cgis.begin(); cgi_it != _cgis.end(); ++cgi_it)
	{
		CGI	&cgi(cgi_it->second);

		if (!cgi.getStateTimedOut() && !cgi.getStateExited() && INVALID_PID != cgi.getPid())
			if (INVALID_PID == kill(cgi.getPid(), SIGTERM))
				ERROR("Failed to kill " << cgi << " while stoping server");
	}
	return ;
}

void	Server::closefds()
{
	for (std::map<pid_t, CGI>::iterator	cgi_it = _cgis.begin(); cgi_it != _cgis.end(); ++cgi_it)
	{
		CGI	&cgi(cgi_it->second);

		if (INVALID_FD != cgi.getInputfd())
			close(cgi.getInputfd());
		if (INVALID_FD != cgi.getOutputfd())
			close(cgi.getOutputfd());
	}
	for (std::map<int, Client>::iterator	client_it = _clients.begin(); client_it != _clients.end(); ++client_it)
	{
		Client	&client = client_it->second;

		if (INVALID_SOCKET != client.getSocket())
			close(client.getSocket());
	}
	close(_socket);
	return ;
}

void	Server::clear()
{
	_clients.clear();
	_cgis.clear();
	return ;
}

void	Server::Stop()
{
	killCGIs();
	closefds();
	clear();
	return ;
}

void	Server::update()
{
	if (Manager::stopRequested)
		return ;

	std::vector<pollfd>	pfds;
	pfds.push_back((pollfd){_socket, POLLIN, 0});
	for (std::map<pid_t, CGI>::iterator it = _cgis.begin(); it != _cgis.end(); ++it)
	{
		pfds.push_back((pollfd){it->second.getInputfd(), POLLOUT, 0});
		pfds.push_back((pollfd){it->second.getOutputfd(), POLLIN, 0});
	}
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		pfds.push_back((pollfd){it->second.getSocket(), POLLIN | POLLOUT, 0});

	int	polled = poll(pfds.data(), pfds.size(), 0);
	if (polled < 0)
		throw Exception("failed to poll clients");
	if (0 == polled)
		return ;
	if (pfds[0].revents & POLLIN)
		AcceptClient();
	updateCGIs(pfds);
	updateClients(pfds);
	return ;
}

void	Server::updateCGIs(const std::vector<pollfd> &pfds)
{
	if (_cgis.empty())
		return ;
	size_t	index = 0;
	std::map<pid_t, CGI>::iterator	cgi_it = _cgis.begin();
	while (cgi_it != _cgis.end())
	{
		CGI	&cgi(cgi_it->second);

		cgi.setInputAvailability(false);
		cgi.setOutputAvailability(false);
		if (cgi.getStateExited() || cgi.getStateTimedOut())
		{
			++index;
			++cgi_it;
			continue;
		}
		if (pfds[index * 2 + 1].revents & POLLOUT)
			cgi.setInputAvailability(true);
		if (pfds[index * 2 + 2].revents & POLLIN)
			cgi.setOutputAvailability(true);
		cgi.update();
		++index;
		++cgi_it;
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

static bool	FinishedReceiveHeader(const std::string &str)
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

void	Server::updateClients(const std::vector<pollfd> &pfds)
{
	if (_clients.empty())
		return ;

	size_t	index = _cgis.size() * 2 + 1;
	while (pfds.begin() + index < pfds.end())
	{
		const std::map<int, Client>::iterator	clientIt = _clients.find((pfds.begin() + index)->fd);
		if (clientIt == _clients.end())
		{
			++index;
			continue;
		}

		Client	&client(clientIt->second);
		try
		{
			if (true == client.getRequest().GetCreatedCgi())
			{
				std::map<pid_t, CGI>::iterator	cgi_it = getCGI(client.getRequest().GetCgiPid());
				if (_cgis.end() != cgi_it)
				{
					CGI	&cgi(cgi_it->second);

					if (true == cgi.getFailure())
						throw CloseConnection();

					if (false == cgi.getIsExecuting())
					{
						if (true == cgi.sendData(client.getRequest().GetRequestInBody()))
							cgi.setIsExecuting(true);
					}
					if (true == cgi.getStateTimedOut())
					{
						client.getRequest().SendRequest(504);
						client.getRequest().SetCreatedCgi(false);
						_cgis.erase(cgi.getPid());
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
						_cgis.erase(cgi.getPid());
						// std::cout << *this << std::endl;
					}
				}
			}
			if (pfds[index].revents & POLLERR)
			{
				socklen_t	err;
				uint32_t	errsize = sizeof(err);

				if (getsockopt(client.getSocket(), SOL_SOCKET, SO_ERROR, &err, &errsize) < 0)
					ERROR("failed to retrieve error for " << client);
				else
					std::cerr << __FILE__"(l:" << __LINE__ << "): " << "client returned an error: " << strerror(err) << std::endl;
				client.setStatus(CLIENT_DISCONNECTED);
			}
			if (pfds[index].revents & (POLLHUP | POLLNVAL))
			{
				client.setStatus(CLIENT_DISCONNECTED);
			}
			if (pfds[index].revents & POLLIN)
				Receive(client);
			if (pfds[index].revents & POLLOUT && FinishedReceiveHeader(client.getData()))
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
		}
		catch (CloseConnection)
		{
			if (true == client.getRequest().GetCreatedCgi())
			{
				std::map<pid_t, CGI>::iterator	cgi_it = getCGI(client.getRequest().GetCgiPid());
				if (_cgis.end() != cgi_it)
				{
					if (INVALID_PID == kill(cgi_it->second.getPid(), SIGTERM))
						ERROR("Failed to kill" << *this);
					close(cgi_it->second.getInputfd());
					close(cgi_it->second.getOutputfd());
					_cgis.erase(cgi_it->second.getPid());
				}
				client.getRequest().SetCreatedCgi(false);
			}
			client.setStatus(CLIENT_DISCONNECTED);
		}
		if (CLIENT_DISCONNECTED == client.getStatus() && false == client.getRequest().GetCreatedCgi())
		{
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
	_clients[new_client.getSocket()] = new_client;
	// std::cout << *this << std::endl;
	return ;
}

pid_t	Server::addCGI(time_t timeout, std::vector<char *> &cgiArgs, std::vector<char *> &cgiEnvp)
{
	CGI	cgi(*this, timeout, cgiArgs, cgiEnvp);
	_cgis[cgi.getPid()] = cgi;
	// std::cout << *this << std::endl;
	return (cgi.getPid());
}

void	Server::Receive(Client &client)
{
	std::string	data(BUFFER_SIZE, '\0');

	_lastReceivedBytes = recv(client.getSocket(), (void *)data.c_str(), BUFFER_SIZE, 0);
	if (INVALID_SOCKET == _lastReceivedBytes)
	{
		ERROR("failed to receive data from " << client);
		throw CloseConnection();
	}
	data.resize(_lastReceivedBytes);
	client.addData(data);
	return ;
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
		{
			ERROR("failed to send data to client");
			throw CloseConnection();
		}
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

const std::map<pid_t, CGI>	&Server::getCGIs() const
{
	return (_cgis);
}

std::map<pid_t, CGI>::iterator	Server::getCGI(pid_t pid)
{
	std::map<pid_t, CGI>::iterator	it = _cgis.begin();
	while (it != _cgis.end() && pid != it->second.getPid())
		++it;
	return (it);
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
	<< "\ncgis:\n" << serv.getCGIs() << "\n}\n";
	return (os);
}
