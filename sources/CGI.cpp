#include <unistd.h>
#include <cstring>
#include <iostream>

#include "CGI.hpp"
#include "Server.hpp"

const time_t	CGI::timeout = 3;

CGI::CGI()
{
	_pid = INVALID_PID;
	_inputfd = -1;
	_server = NULL;
	_startTime = time(NULL);
}

CGI::CGI(Server &serv)
{
	_pid = INVALID_PID;
	_inputfd = -1;
	_server = &serv;
	_startTime = time(NULL);
	return ;
}

CGI::CGI(const CGI &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_inputfd = other._inputfd;
		_outputfd = other._outputfd;
		_server = other._server;
		_startTime = other.getStartTime();
	}
	return ;
}

CGI	&CGI::operator=(const CGI &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_inputfd = other._inputfd;
		_outputfd = other._outputfd;
		_server = other._server;
		_startTime = other._startTime;
	}
	return (*this);
}

CGI::~CGI()
{
	close(_inputfd);
	close(_outputfd);
	_inputfd = -1;
	_outputfd = -1;
	return ;
}

int	CGI::getPid() const
{
	return (_pid);
}

const Server	&CGI::getServer() const
{
	return (*_server);
}

time_t			CGI::getStartTime() const
{
	return (_startTime);
}

time_t			CGI::getTimeout() const
{
	return (timeout);
}

status	CGI::WriteInput(const std::string &data)
{
	if (INVALID_PID == _pid || -1 == _inputfd)
		return (FAILURE);
	if (-1 == write(_inputfd, data.c_str(), data.length()))
	{
		std::cerr << "CGI: Error: failed to send data to input fd: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	return (SUCCESS);
}

std::string CGI::ReadOutput()
{
	const size_t	buffer_size = 1024;
	char			buffer[buffer_size];
	std::string		data;

	if (INVALID_PID == _pid || -1 == _outputfd)
		return ("");
	while (true)
	{
		int status = read(_outputfd, buffer, buffer_size);
		if (-1 == status)
		{
			std::cerr << "CGI: Error: failed to read ouput fd: " << strerror(errno) << std::endl;
			return (data);
		}
		if (0 == status)
			break;
		data.append(buffer);
	}
	return (data);
}

int	CGI::Exec(char * const *cgiArgs, char * const *cgiEnvp)
{
	int		input_pipe[2];
	int		output_pipe[2];

	if (!cgiArgs || !cgiArgs[0])
		return (FAILURE);
	if (0 != access(cgiArgs[0], F_OK))
	{
		std::cerr << "CGI: Error: '" << cgiArgs[0] << "' not found" << std::endl;
		return (FAILURE);
	}
	if (0 != access(cgiArgs[0], X_OK))
	{
		std::cerr << "CGI: Error: cannot execute '" << cgiArgs[0] << "'" << std::endl;
		return (FAILURE);
	}
	if (-1 == pipe(input_pipe))
	{
		std::cerr << "CGI: Error: failed to create pipe: " << strerror(errno) << std::endl;
		return (FAILURE);
	}
	if (-1 == pipe(output_pipe))
	{
		std::cerr << "CGI: Error: failed to create pipe: " << strerror(errno) << std::endl;
		close(input_pipe[0]);
		close(input_pipe[1]);
		return (FAILURE);
	}

	int	pid = fork();
	if (INVALID_PID == pid)
	{
		std::cerr << "CGI: Error: " << strerror(errno) << std::endl;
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
			std::cerr << "CGI: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		close(input_pipe[0]);
		close(input_pipe[1]);
		if (-1 == dup2(output_pipe[1], STDOUT_FILENO))
		{
			std::cerr << "CGI: Error: failed to dup2 STDIN: " << strerror(errno) << std::endl;
			_server->Stop();
			return (INVALID_PID);
		}
		close(output_pipe[0]);
		close(output_pipe[1]);
		_server->Stop();
		execve(cgiArgs[0], cgiArgs, cgiEnvp);
		std::cerr << "CGI: Error: failed to run: '" << cgiArgs[0] << "': " << strerror(errno) << std::endl;
		return (INVALID_PID);
	}
	_pid = pid;
	_inputfd = input_pipe[1];
	_outputfd = output_pipe[0];
	close(input_pipe[0]);
	close(output_pipe[1]);
	return (pid);
}

std::ostream	&operator<<(std::ostream &os, const CGI &cgi)
{
	os << "CGI: { pid: " << cgi.getPid() << "}";
	return (os);
}
