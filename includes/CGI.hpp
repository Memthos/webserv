#ifndef CGI_HPP
# define CGI_HPP

# include <ctime>
# include <string>

# include "types.hpp"

class	Server;

class	CGI
{
	private:
		int				_pid;
		int				_inputfd;
		int				_outputfd;
		Server			*_server;
		time_t			_startTime;
	public:
		CGI();
		CGI(Server &serv);
		CGI(const CGI &other);
		CGI	&operator=(const CGI &other);
		~CGI();

		const static time_t	timeout;

		int				getPid() const;
		const Server	&getServer() const;
		time_t			getStartTime() const;
		time_t			getTimeout() const;

		status		WriteInput(const std::string &data);
		std::string	ReadOutput();
		pid_t		Exec(char * const *cgiArgs, char * const *cgiEnvp);
};

std::ostream	&operator<<(std::ostream &os, const CGI &cgi);

#endif
