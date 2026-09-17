#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <cstring>
# include <unistd.h>
# include <cerrno>

# include "IDevice.hpp"
# include "utils.hpp"

class Client : public IDevice
{
	public:
		Client();
		Client(int sock, struct sockaddr_in sin);
		Client(const Client &other);
		Client	&operator=(const Client &other);
		~Client();

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
