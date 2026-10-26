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

Cgi::~Cgi()
{
	close(_inputfd);
	close(_outputfd);
	_inputfd = -1;
	_outputfd = -1;
	return ;
}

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

status	Cgi::WriteInput(const std::string &data)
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

std::string Cgi::ReadOutput(size_t buffer_size)
{
	std::string	data(buffer_size, '\0');

	if (INVALID_PID == _pid || INVALID_SOCKET == _client->getSocket() || -1 == _outputfd)
		return ("");
	if (-1 == read(_outputfd, &data[0], buffer_size))
	{
		std::cerr << "Cgi: Error: failed to read ouput fd: " << strerror(errno) << std::endl;
		return ("");
	}
	return (data);
}

int	Cgi::Exec(const std::string &path)
{
	int		input_pipe[2];
	int		output_pipe[2];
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
	if (-1 == pipe(input_pipe))
	{
		std::cerr << "Cgi: Error: failed to create pipe: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	if (-1 == pipe(output_pipe))
	{
		std::cerr << "Cgi: Error: failed to create pipe: " << strerror(errno) << std::endl;
		close(input_pipe[0]);
		close(input_pipe[1]);
		return (FAILURE);
	}

	int	pid = fork();
	if (INVALID_PID == pid)
	{
		std::cerr << "Cgi: Error: " << strerror(errno) << std::endl;
		close(input_pipe[0]);
		close(input_pipe[1]);
		close(output_pipe[0]);
		close(output_pipe[1]);
		return (FAILURE);
	}
	if (0 == pid)
	{
		if (-1 == dup2(input_pipe[1], STDIN_FILENO))
		{
			std::cerr << "Cgi: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		close(input_pipe[0]);
		close(input_pipe[1]);
		if (-1 == dup2(output_pipe[1], STDOUT_FILENO))
		{
			std::cerr << "Cgi: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		close(output_pipe[0]);
		close(output_pipe[1]);
		_server->Stop();
		execve(args[0], args, NULL);
		return (INVALID_PID);
	}
	_pid = pid;
	_inputfd = input_pipe[1];
	_outputfd = output_pipe[0];
	close(input_pipe[0]);
	close(output_pipe[1]);
	return (pid);
}

std::ostream	&operator<<(std::ostream &os, const Cgi &cgi)
{
	os << "Cgi: { pid: " << cgi.getPid() << "}";
	return (os);
}
