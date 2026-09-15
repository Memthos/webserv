#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <unistd.h>
# include <cstring>
# include <errno.h>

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

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

#endif
