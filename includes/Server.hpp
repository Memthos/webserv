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
# include "Parser.hpp"
# include "Request.hpp"
# include "requests.hpp"
# include "Exceptions.hpp"
# include "Signal.hpp"
# include "utils.hpp"

# define SERVER_ERROR(msg) (std::cout << "Server(l:" << __LINE__ << "): " << msg <<": " << strerror(errno) << std::endl)

class	Cgi;

class Server : public IDevice
{
	private:
		t_config	_config;

		std::map<int, Client>	_clients;
		std::map<int, Cgi>		_cgis;
		std::vector<pollfd>		_pollfds;

		static server_status	_status;

		status		AcceptClient();
		size_t		updateCgis();
		std::string	Receive(const Client &client);

	public:
		Server();
		Server(const std::string &config_name);
		Server(const Server &other);
		~Server();

		void	Parser(const std::string &config_name);
		void	Get(const std::string &req_data, const std::string &req_path, const Client &_client);

		status	Start();
		status	Run();
		void	Stop();
		status	Send(const Client &client, const std::string &data) const;

		uint32			getAddress() const;
		uint16			getPort() const;
		int				getSocket() const;
		sockaddr_in		getSin() const;
		const t_config	&getConfig() const;

		static server_status	getStatus();
		static void				setStatus(server_status status);

		const std::map<int, Client>	&getClients() const;
		const std::map<int, Cgi>	&getCgis() const;
		const std::vector<pollfd>	&getPollfds() const;
};

std::ostream	&operator<<(std::ostream &os, const Server &serv);

#endif
