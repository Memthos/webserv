#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <cstring>

# include "IDevice.hpp"
# include "utils.hpp"

typedef enum e_client_status
{
	CLIENT_CONNECTED,
	CLIENT_DISCONNECTED,
}	client_status;

class Client : public IDevice
{
	private:
		client_status	_status;
		std::string		_pendingData;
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

		client_status	getStatus() const;
		void			setStatus(client_status status);

		const std::string	&getData() const;
		void				addData(const std::string &data);
		void				clearData();
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
