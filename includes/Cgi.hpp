#ifndef CGI_HPP
# define CGI_HPP

#include <iostream>
#include <string>
#include <cerrno>
#include <unistd.h>

# include "Server.hpp"
# include "Client.hpp"

class	Server;

class Cgi
{
	private:
		int				_pid;
		Server			*_server;
		const Client	*_client;
	public:
		Cgi();
		Cgi(Server &serv, const Client &client);
		Cgi(const Cgi &other);
		Cgi	&operator=(const Cgi &other);
		~Cgi();

		int				getPid() const;
		const Server	&getServer() const;
		const Client	&getClient() const;

		int	Exec(const std::string &path);
};

std::ostream	&operator<<(std::ostream &os, const Cgi &cgi);

#endif
