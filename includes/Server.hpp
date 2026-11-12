#ifndef SERVER_HPP
# define SERVER_HPP

# include <poll.h>
#include <sys/types.h>
# include <vector>
# include <string>
# include <cstring>
# include <map>
# include <cerrno>

# include "IDevice.hpp"
# include "Parser.hpp"
# include "Client.hpp"
# include "Request.hpp"
# include "Cgi.hpp"

# define BUFFER_SIZE 1024

# define SERVER_ERROR(msg) (std::cout << "Server(l:" << __LINE__ << "): " << msg <<": " << strerror(errno) << std::endl)

class Server : public IDevice
{
	private:
		Server();

		t_config	_config;

		std::map<int, Client>	_clients;
		std::map<int, Cgi>		_cgis;
		std::vector<pollfd>		_pollfds;
		ssize_t					_lastReceivedBytes;

		static server_status	_status;

		status		AcceptClient();
		size_t		updateCgis();
		bool		FinishedReceiveHeader(const std::string str);

	public:
		Server(const std::string &config_name);
		Server(const Server &other);
		~Server();

		void	Parser(const std::string &config_name);

		status	Start();
		status	Run();
		void	Stop();
		status	Send(const Client &client, const std::string &data) const;
		bool	Receive(Client &client);

		uint32			getAddress() const;
		uint16			getPort() const;
		int				getSocket() const;
		sockaddr_in		getSin() const;
		const t_config	&getConfig() const;
		ssize_t			getLastReceivedBytes() const;

		static server_status	getStatus();
		static void				setStatus(server_status status);

		const std::map<int, Client>	&getClients() const;
		const std::map<int, Cgi>	&getCgis() const;
		const std::vector<pollfd>	&getPollfds() const;

		class ServerErrorException : public std::exception
		{
			private:
				const std::string	_error_msg;
			public:
				ServerErrorException(const std::string error);
				~ServerErrorException() throw();
				const char	*what() const throw();
		};
};

std::ostream	&operator<<(std::ostream &os, const Server &serv);

#endif
