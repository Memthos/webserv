#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <unistd.h>
# include <cstring>
# include <errno.h>
# include <arpa/inet.h>

# include "utils.hpp"

class Server
{
	private:
		unsigned int		_address;
		unsigned short int	_port;
		int					_socket;
		struct sockaddr_in	_sin;

		int	GenerateSocket();
		int	BindSocket();
		int	Listen();

	public:
		Server();
		Server(unsigned int address, unsigned short int port);
		~Server();

		int	Run();

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

#endif
