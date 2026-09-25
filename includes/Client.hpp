#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <cstring>

# include "IDevice.hpp"
# include "utils.hpp"

class Client : public IDevice
{
	public:
		Client();
		Client(int sock, sockaddr_in sin);
		Client(const Client &other);
		Client	&operator=(const Client &other);
		~Client();

		uint32		getAddress() const;
		uint16		getPort() const;
		int			getSocket() const;
		sockaddr_in	getSin() const;
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
