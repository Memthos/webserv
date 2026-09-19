#ifndef IDEVICE_HPP
# define IDEVICE_HPP

# include <arpa/inet.h>

class IDevice
{
	protected:
		unsigned int		_address;
		unsigned short int	_port;
		int					_socket;
		struct sockaddr_in	_sin;
	public:
		virtual ~IDevice() {}
		virtual unsigned int		getAddress() const = 0;
		virtual unsigned short int	getPort() const = 0;
		virtual int					getSocket() const = 0;
};

#endif
