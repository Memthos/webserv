#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <cstring>

# include "IDevice.hpp"
# include "utils.hpp"

class Client : public IDevice
{
	private:
		std::string	_pendingData;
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

		const std::string	&getData() const;
		void				addData(const std::string &data);
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
