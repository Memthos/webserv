#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include <map>
# include <unistd.h>
# include <cstring>
# include <netdb.h>
# include <poll.h>
# include <cerrno>

# include "IDevice.hpp"
# include "Client.hpp"
# include "utils.hpp"

class Server : public IDevice
{
	private:
		int	GenerateSocket();
		int	BindSocket();
		int	Listen();

	public:
		Server();
		Server(unsigned int address, unsigned short int port);
		~Server();

		int	Run();

		int	Send(const std::string &data) const;
		int	Receive(const Client &client, std::string &data) const;

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

#endif
