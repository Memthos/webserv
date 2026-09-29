#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <fstream>
# include <string>
# include <vector>
# include <map>
# include <algorithm>
# include <cstring>
# include <csignal>
# include <cerrno>
# include <poll.h>
# include <unistd.h>
# include <sys/wait.h>

# include "IDevice.hpp"
# include "Client.hpp"
# include "Cgi.hpp"
# include "Signal.hpp"
# include "utils.hpp"

# define SERVER_ERROR(msg) (std::cout << "Server(l:" << __LINE__ << "): " << msg <<": " << strerror(errno) << std::endl)

class	Cgi;

typedef struct s_location
{
	std::string					path;
	std::vector<std::string>	allow_methods;
	std::string					redirection;
	std::string					root;
	bool						autoindex;
	std::string					index;
	std::map<bool, std::string>	sendfile;
	std::string					fast_cgi;
}	t_location;

typedef struct s_config
{
	s_config();

	uint32							address;
	uint16							port;
	std::string						servername;
	std::map<uint16, std::string>	error_page;
	uint32							client_max_body_size;
	std::string						root;
	std::string						index;
	std::vector<t_location>			locations;
}	t_config;

class Server : public IDevice
{
	private:
		std::vector<t_config>	_config;

		std::map<int, Client>	_clients;
		std::map<int, Cgi>		_cgis;
		std::vector<pollfd>		_pollfds;

		static server_status	_status;

		status		AcceptClient();
		size_t		updateCgis();
		std::string	Receive(const Client &client);

	public:
		Server(const std::string &config_name);
		Server(const Server &other);
		~Server();

		void	DefaultParser();
		void	Parser(const std::string &config_name);

		status	Start();
		status	Run();
		void	Stop();

		uint32		getAddress() const;
		uint16		getPort() const;
		int			getSocket() const;
		sockaddr_in	getSin() const;

		static server_status	getStatus();
		static void				setStatus(server_status status);

		const std::map<int, Client>	&getClients() const;
		const std::map<int, Cgi>	&getCgis() const;
		const std::vector<pollfd>	&getPollfds() const;
};

std::ostream	&operator<<(std::ostream &os, const Server &serv);

class ConfigError : public std::exception
{
	private:
		std::string	_error;
	public:
		ConfigError(const std::string &str);
		~ConfigError() throw();
		const char*	what() const throw();
};

#endif
