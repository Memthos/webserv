#ifndef CGI_HPP
# define CGI_HPP

#include <iostream>
#include <string>
#include <ctime>
#include <cerrno>
#include <unistd.h>

# include "Server.hpp"
# include "Client.hpp"

class	Server;

class Cgi
{
	private:
		int				_pid;
		int				_inputfd;
		Server			*_server;
		const Client	*_client;
		time_t			_startTime;
	public:
		Cgi();
		Cgi(Server &serv, const Client &client);
		Cgi(const Cgi &other);
		Cgi	&operator=(const Cgi &other);
		~Cgi();

		const static time_t	timeout;

		int				getPid() const;
		const Server	&getServer() const;
		const Client	&getClient() const;
		time_t			getStartTime() const;
		time_t			getTimeout() const;

		status	SendData(const std::string &data);
		pid_t	Exec(const std::string &path);
};

std::ostream	&operator<<(std::ostream &os, const Cgi &cgi);

#endif
