#ifndef SERVER_HPP
# define SERVER_HPP

# include <poll.h>
#include <sys/types.h>
# include <vector>
# include <string>
# include <map>
# include <cerrno>

# include "IDevice.hpp"
# include "Parser.hpp"
# include "Client.hpp"
# include "Request.hpp"
# include "CGI.hpp"

# define ERROR(msg) (std::cerr << __FILE__"(l:" << __LINE__ << "): " << msg << ": " << strerror(errno) << std::endl)

class Server : public IDevice
{
	private:
		t_config	_config;

		std::map<int, Client>	_clients;
		std::vector<CGI>		_cgis;
		std::vector<pollfd>		_pollfds;
		ssize_t					_lastReceivedBytes;

		void		AcceptClient();
		uint16		updateCGIs();
		bool		FinishedReceiveHeader(const std::string &str);

	public:
		Server(t_config &config);
		Server(const Server &other);
		~Server();

		void	Start();
		void	update();
		void	Stop();
		void	Send(const Client &client, const std::string &data) const;
		void	Receive(Client &client);
		pid_t	addCGI(time_t timeout, char *const *cgiArgs, char *const *cgiEnvp);

		uint32			getAddress() const;
		uint16			getPort() const;
		int				getSocket() const;
		sockaddr_in		getSin() const;
		const t_config	&getConfig() const;
		ssize_t			getLastReceivedBytes() const;

		const std::map<int, Client>	&getClients() const;
		const std::vector<CGI>		&getCGIs() const;
		const std::vector<pollfd>	&getPollfds() const;
};

std::ostream	&operator<<(std::ostream &os, const Server &serv);

#endif
