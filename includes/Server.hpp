#ifndef SERVER_HPP
# define SERVER_HPP

# include <string>
# include <vector>
# include <map>
# include <sys/types.h>
# include <poll.h>
# include "IDevice.hpp"
# include "Parser.hpp"
# include "Client.hpp"
# include "Request.hpp"
# include "CGI.hpp"

class Server : public IDevice
{
	private:
		t_config	_config;

		std::map<int, Client>	_clients;
		std::map<pid_t, CGI>	_cgis;
		ssize_t					_lastReceivedBytes;

		void	AcceptClient();
		void	updateCGIs(const std::vector<pollfd>::iterator &pfds);
		void	updateClients(const std::vector<pollfd>::iterator &pfds);
		bool	FinishedReceiveHeader(const std::string &str);

	public:
		Server(t_config &config);
		Server(const Server &other);
		~Server();

		void	Start();
		void	update(const std::vector<pollfd>::iterator &pfds);
		void	killCGIs();
		void	closefds();
		void	clear();
		void	Stop();
		bool	Send(const Client &client, const std::string &data) const;
		void	Receive(Client &client);
		pid_t	addCGI(time_t timeout, std::vector<char *> &cgiArgs, std::vector<char *> &cgiEnvp);

		uint32_t					getAddress() const;
		uint16_t					getPort() const;
		int							getSocket() const;
		sockaddr_in					getSin() const;
		const t_config				&getConfig() const;
		ssize_t						getLastReceivedBytes() const;

		const std::map<int, Client>				&getClients() const;
		const std::map<pid_t, CGI>				&getCGIs() const;
		std::map<pid_t, CGI>::iterator			getCGI(pid_t pid);
};

std::ostream	&operator<<(std::ostream &os, const Server &serv);

#endif
