#include "Cgi.hpp"

const time_t	Cgi::timeout = 3;

Cgi::Cgi()
{
	_pid = INVALID_PID;
	_inputfd = INVALID_SOCKET;
	_client = NULL;
	_server = NULL;
	_startTime = time(NULL);
}

Cgi::Cgi(Server &serv, const Client &client)
{
	_pid = INVALID_PID;
	_inputfd = INVALID_SOCKET;
	_server = &serv;
	_client = &client;
	_startTime = time(NULL);
	return ;
}

Cgi::Cgi(const Cgi &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_inputfd = other.getInputFd();
		_server = other._server;
		_client = other._client;
		_startTime = other.getStartTime();
	}
	return ;
}

Cgi	&Cgi::operator=(const Cgi &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_inputfd = other.getInputFd();
		_server = other._server;
		_client = other._client;
		_startTime = other._startTime;
	}
	return (*this);
}

Cgi::~Cgi() {}

int	Cgi::getPid() const
{
	return (_pid);
}

int	Cgi::getInputFd() const
{
	return (_inputfd);
}

const Server	&Cgi::getServer() const
{
	return (*_server);
}

const Client	&Cgi::getClient() const
{
	return (*_client);
}

time_t			Cgi::getStartTime() const
{
	return (_startTime);
}

time_t			Cgi::getTimeout() const
{
	return (timeout);
}

int	Cgi::Exec(const std::string &path)
{
	char	*args[] = {(char *)path.c_str(), NULL};

	if (INVALID_SOCKET == _client->getSocket() || path.empty())
		return (FAILURE);
	if (0 != access(path.c_str(), F_OK))
	{
		std::cerr << "Error: '" << path << "' not found" << std::endl;
		return (FAILURE);
	}
	if (0 != access(path.c_str(), X_OK))
	{
		std::cerr << "Error: cannot execute '" << path << "'" << std::endl;
		return (FAILURE);
	}

	int	pid = fork();
	if (INVALID_PID == pid)
	{
		std::cerr << "Error: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	if (0 == pid)
	{
		if (INVALID_PID == dup2(_client->getSocket(), STDOUT_FILENO))
		{
			std::cerr << "Error: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		_server->Stop();
		execve(args[0], args, NULL);
		return (INVALID_PID);
	}
	_pid = pid;
	return (pid);
}

std::ostream	&operator<<(std::ostream &os, const Cgi &cgi)
{
	os << "Cgi: { pid: " << cgi.getPid() << "}";
	return (os);
}
