#include "Cgi.hpp"

const time_t	Cgi::timeout = 3;

Cgi::Cgi()
{
	_pid = INVALID_PID;
	_inputfd = -1;
	_client = NULL;
	_server = NULL;
	_startTime = time(NULL);
}

Cgi::Cgi(Server &serv, const Client &client)
{
	_pid = INVALID_PID;
	_inputfd = -1;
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
		_inputfd = other._inputfd;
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
		_inputfd = other._inputfd;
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

status	Cgi::SendData(const std::string &data)
{
	if (INVALID_PID == _pid || INVALID_SOCKET == _client->getSocket() || -1 == _inputfd)
		return (FAILURE);
	if (-1 == write(_inputfd, data.c_str(), data.length()))
	{
		std::cerr << "Cgi: Error: failed to send data to input fd: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	return (SUCCESS);
}

int	Cgi::Exec(const std::string &path)
{
	int		_pipe[2];
	char	*args[] = {(char *)path.c_str(), NULL};

	if (INVALID_SOCKET == _client->getSocket() || path.empty())
		return (FAILURE);
	if (0 != access(path.c_str(), F_OK))
	{
		std::cerr << "Cgi: Error: '" << path << "' not found" << std::endl;
		return (FAILURE);
	}
	if (0 != access(path.c_str(), X_OK))
	{
		std::cerr << "Cgi: Error: cannot execute '" << path << "'" << std::endl;
		return (FAILURE);
	}
	if (-1 == pipe(_pipe))
	{
		std::cerr << "Cgi: Error: failed to create pipe: " << strerror(errno) << std::endl;
		return (FAILURE);
	}

	int	pid = fork();
	if (INVALID_PID == pid)
	{
		std::cerr << "Cgi: Error: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	if (0 == pid)
	{
		if (-1 == dup2(_pipe[0], STDIN_FILENO))
		{
			std::cerr << "Cgi: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		close(_pipe[0]);
		close(_pipe[1]);
		if (-1 == dup2(_client->getSocket(), STDOUT_FILENO))
		{
			std::cerr << "Cgi: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		_server->Stop();
		execve(args[0], args, NULL);
		return (INVALID_PID);
	}
	_pid = pid;
	_inputfd = _pipe[1];
	close(_pipe[0]);
	return (pid);
}

std::ostream	&operator<<(std::ostream &os, const Cgi &cgi)
{
	os << "Cgi: { pid: " << cgi.getPid() << "}";
	return (os);
}
