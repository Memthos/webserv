#include <iostream>
#include <string>
#include <cerrno>
#include <unistd.h>
#include <sys/wait.h>
#include "Server.hpp"
#include "Client.hpp"

int	exec_cgi(const Client &dst, const std::string path, Server &serv)
{
	if (INVALID_SOCKET == dst.getSocket() || path.empty())
		return (1);
	if (0 != access(path.c_str(), F_OK))
	{
		std::cerr << "Error: '" << path << "' not found" << std::endl;
		return (1);
	}
	if (0 != access(path.c_str(), X_OK))
	{
		std::cerr << "Error: cannot execute '" << path << "'" << std::endl;
		return (1);
	}
	int	pid = fork();
	if (-1 == pid)
	{
		std::cerr << "Error: " << strerror(errno) << std::endl;
		return (1);
	}
	if (0 == pid)
	{
		if (-1 == dup2(dst.getSocket(), STDOUT_FILENO))
		{
			std::cerr << "Error: " << strerror(errno) << std::endl;
			return (-1);
		}
		serv.Stop();
		char	*args[] = {(char *)path.c_str(), NULL};
		execve(path.c_str(), args, NULL);
		return (-1);
	}
	waitpid(pid, NULL, 0);
	return (0);
}
