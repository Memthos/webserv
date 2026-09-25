#ifndef IDEVICE_HPP
# define IDEVICE_HPP

# include <arpa/inet.h>
# include "types.hpp"

class IDevice
{
	protected:
		uint32		_address;
		uint16		_port;
		int			_socket;
		sockaddr_in	_sin;
	public:
		virtual ~IDevice() {}
		virtual unsigned int		getAddress() const = 0;
		virtual unsigned short int	getPort() const = 0;
		virtual int					getSocket() const = 0;
		virtual	sockaddr_in	getSin() = 0;
};

#endif
