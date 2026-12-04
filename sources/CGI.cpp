#include <iostream>
#include <cstring>
#include <csignal>
#include <wait.h>
#include <unistd.h>
#include "CGI.hpp"
#include "Server.hpp"
#include "Exception.hpp"
#include "Signal.hpp"

CGI::CGI()
{
	_pid = INVALID_PID;
	_inputfd = -1;
	_outputfd = -1;
	_exit_status = -1;
	_input_available = false;
	_output_available = false;
	_exited = false;
	_timed_out = false;
	_server = NULL;
	_startTime = time(NULL);
	_timeout = 20;
	return ;
}

CGI::CGI(Server &serv, time_t timeout)
{
	_pid = INVALID_PID;
	_exit_status = -1;
	_inputfd = -1;
	_outputfd = -1;
	_input_available = false;
	_output_available = false;
	_exited = false;
	_timed_out = false;
	_isExecuting = false;
	_finishedRequest = false;
	_server = &serv;
	_startTime = time(NULL);
	_timeout = timeout;
	if (_timeout < 0)
		_timeout = 20;
	return ;
}

CGI::CGI(const CGI &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_exit_status = other._exit_status;
		_inputfd = -1;
		if (other._inputfd != -1)
			_inputfd = dup(other._inputfd);
		_outputfd = -1;
		if (_outputfd != -1)
			_outputfd = dup(other._outputfd);
		if ((INVALID_FD == _inputfd && INVALID_FD != other._inputfd) || (INVALID_FD == _outputfd && INVALID_FD != other._outputfd))
			throw Exception("failed to dup cgi fds");
		_input_available = other._input_available;
		_output_available = other._output_available;
		_exited = other._exited;
		_isExecuting = other._isExecuting;
		_finishedRequest = other._finishedRequest;
		_timed_out = other._timed_out;
		_server = other._server;
		_startTime = other.getStartTime();
		_timeout = other._timeout;
	}
	return ;
}

CGI	&CGI::operator=(const CGI &other)
{
	if (this != &other)
	{
		_pid = other.getPid();
		_exit_status = other._exit_status;
		_inputfd = -1;
		if (other._inputfd != -1)
			_inputfd = dup(other._inputfd);
		_outputfd = -1;
		if (_outputfd != -1)
			_outputfd = dup(other._outputfd);
		if ((INVALID_FD == _inputfd && INVALID_FD != other._inputfd) || (INVALID_FD == _outputfd && INVALID_FD != other._outputfd))
			throw Exception("failed to dup cgi fds");
		_input_available = other._input_available;
		_output_available = other._output_available;
		_exited = other._exited;
		_isExecuting = other._isExecuting;
		_finishedRequest = other._finishedRequest;
		_timed_out = other._timed_out;
		_server = other._server;
		_startTime = other._startTime;
		_timeout = other._timeout;
	}
	return (*this);
}

CGI::~CGI()
{
	if (INVALID_FD != _inputfd)
		close(_inputfd);
	if (INVALID_FD != _outputfd)
		close(_outputfd);
	_inputfd = -1;
	_outputfd = -1;
	return ;
}

int	CGI::getPid() const
{
	return (_pid);
}

int	CGI::getInputfd() const
{
	return (_inputfd);
}

int	CGI::getOutputfd() const
{
	return (_outputfd);
}

bool	CGI::getInputAvailability() const
{
	return (_input_available);
}

void	CGI::setInputAvailability(bool state)
{
	_input_available = state;
	return ;
}

bool	CGI::getOutputAvailability() const
{
	return (_output_available);
}

void	CGI::setOutputAvailability(bool state)
{
	_output_available = state;
	return ;
}

const Server	&CGI::getServer() const
{
	return (*_server);
}

time_t	CGI::getStartTime() const
{
	return (_startTime);
}

time_t	CGI::getTimeout() const
{
	return (_timeout);
}

int	CGI::getExitStatus() const
{
	return (_exit_status);
}

bool	CGI::getStateExited() const
{
	return (_exited);
}

void	CGI::setStateExited(bool state)
{
	_exited = state;
	return ;
}

bool	CGI::getStateTimedOut() const
{
	return (_timed_out);
}

void	CGI::setStateTimedOut(bool state)
{
	_timed_out = state;
	return ;
}

bool			CGI::getFinishedRequest() const
{
	return (_finishedRequest);
}
void			CGI::setFinishedRequest(bool state)
{
	_finishedRequest = state;
}
bool			CGI::getIsExecuting() const
{
	return (_isExecuting);
}
void			CGI::setIsExecuting(bool state)
{
	_isExecuting = state;
}

void	CGI::update()
{
	if (INVALID_PID == _pid)
		return ;
	checkProcess();
	if (time(NULL) > getStartTime() + getTimeout())
	{
		if (INVALID_PID == kill(getPid(), SIGTERM))
			ERROR("Failed to kill" << *this);
		// std::cout << *this << " timed out" << std::endl;
		_timed_out = true;
	}
	return ;
}

bool	CGI::sendData(const std::string &data)
{
	size_t	total = 0;

	if (INVALID_PID == _pid || INVALID_FD == _inputfd || !_input_available)
		return (false);
	if (data.empty())
		return (true);
	while (total < data.length())
	{
		std::string	data_to_send = data.substr(total);

		ssize_t sent = write(_inputfd, data_to_send.c_str(), data_to_send.length());
		if (-1 == sent)
			throw Exception("failed send data to CGI");
		if (0 == sent)
			break;
		total += sent;
	}
	return (true);
}

bool	CGI::receiveData(std::string &data)
{
	std::string	buffer(BUFFER_SIZE, '\0');

	if (INVALID_PID == _pid || INVALID_FD == _outputfd || !_output_available)
		return (false);
	data.clear();
	while (true)
	{
		int nread = read(_outputfd, (void *)buffer.c_str(), BUFFER_SIZE);
		if (-1 == nread)
			throw Exception("failed to receive data from CGI");
		if (0 == nread)
			break;
		data.append(buffer.substr(0, nread));
		if (nread < BUFFER_SIZE)
			break;
	}
	return (true);
}

void	CGI::exec(char * const *cgiArgs, char * const *cgiEnvp)
{
	int		input_pipe[2];
	int		output_pipe[2];

	if (!cgiArgs || !cgiArgs[0])
		return ;
	if (0 != access(cgiArgs[0], F_OK))
		throw Exception("CGI executable file not found");
	if (0 != access(cgiArgs[0], X_OK))
		throw Exception("cannot execute CGI file");
	if (-1 == pipe(input_pipe))
		throw Exception("failed to create input pipe");
	if (-1 == pipe(output_pipe))
	{
		close(input_pipe[0]);
		close(input_pipe[1]);
		throw Exception("failed to create output pipe");
	}

	int	pid = fork();
	if (INVALID_PID == pid)
	{
		close(input_pipe[0]);
		close(input_pipe[1]);
		close(output_pipe[0]);
		close(output_pipe[1]);
		throw Exception("failed to fork process");
	}
	if (0 == pid)
	{
		Signal(SIGINT, SIG_DFL);
		Signal(SIGQUIT, SIG_DFL);
		Signal(SIGTERM, SIG_DFL);

		if (-1 == dup2(input_pipe[0], STDIN_FILENO))
		{
			close(input_pipe[0]);
			close(input_pipe[1]);
			close(output_pipe[0]);
			close(output_pipe[1]);
			_server->Stop();
			throw Exception("failed stdin dup2");
		}
		close(input_pipe[0]);
		close(input_pipe[1]);
		if (-1 == dup2(output_pipe[1], STDOUT_FILENO))
		{
			close(input_pipe[0]);
			close(input_pipe[1]);
			close(output_pipe[0]);
			close(output_pipe[1]);
			_server->Stop();
			throw Exception("failed stdout dup2");
		}
		close(output_pipe[0]);
		close(output_pipe[1]);
		_server->Stop();
		execve(cgiArgs[0], cgiArgs, cgiEnvp);
		throw Exception("could not execute CGI");
	}
	_pid = pid;
	_inputfd = input_pipe[1];
	_outputfd = output_pipe[0];
	close(input_pipe[0]);
	close(output_pipe[1]);
	return ;
}

void	CGI::checkProcess()
{
	int	exit_status;
	int	status;

	if (INVALID_PID == _pid || _exited || _timed_out)
		return ;
	status = waitpid(_pid, &exit_status, WNOHANG);
	if (status < 0)
	{
		ERROR("failed to wait for process");
		return ;
	}
	if (0 == status)
		return ;
	if (WIFEXITED(exit_status))
		exit_status = WEXITSTATUS(exit_status);
	else if (WIFSIGNALED(exit_status))
		exit_status = WTERMSIG(exit_status) + 128;
	_exit_status = exit_status;
	_exited = true;
	std::cout << "CGI exited" << std::endl;
	return ;
}

std::ostream	&operator<<(std::ostream &os, const CGI &cgi)
{
	os << "CGI: { pid: " << cgi.getPid() << ", input fd: " << cgi.getInputfd() << ", output fd: " << cgi.getOutputfd() << "}";
	return (os);
}
