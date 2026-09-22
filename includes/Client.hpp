#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <cstring>
# include <poll.h>

# include "IDevice.hpp"
# include "utils.hpp"

class Client : public IDevice
{
	private:
		pollfd	_pollfd;
	public:
		Client();
		Client(int sock, sockaddr_in sin);
		Client(const Client &other);
		Client	&operator=(const Client &other);
		~Client();

		uint32	getAddress() const;
		uint16	getPort() const;
		int		getSocket() const;
		pollfd	getPollfd() const;
		void	setPollfdEvents(uint16 events);
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
