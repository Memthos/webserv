#ifndef CGI_HPP
# define CGI_HPP

#include <iostream>
#include <string>
#include <cerrno>
#include <unistd.h>

# include "Server.hpp"
# include "Client.hpp"

class Cgi
{
	private:
		Server	&_server;
		Client	&_client;
	public:
		Cgi(Server &serv, Client &client);
		~Cgi();

		int	Exec(const std::string &path);
};

#endif
