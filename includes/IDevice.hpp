#ifndef IDEVICE_HPP
# define IDEVICE_HPP

# include <netinet/in.h>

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

		virtual uint32		getAddress() const = 0;
		virtual uint16		getPort() const = 0;
		virtual int			getSocket() const = 0;
		virtual	sockaddr_in	getSin() const = 0;
};

#endif
