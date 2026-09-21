#include "Server.hpp"

std::string	iptos(uint32	addr)
{
	const uint32		ip_size = 4;
	std::string			ip;
	std::stringstream	ss(ip);

	for (uint32 i = 0; i < ip_size; ++i)
	{
		ss << ((addr >> (24 - 8 * i)) & 0xFF);
		if (i < ip_size - 1)
			ss << ".";
	}
	ss >> ip;
	return (ip);
}

uint32		stoip(std::string addr)
{
	std::stringstream	ss(addr);
	uint32	ip = 0;
	uint16	a;
	uint16	b;
	uint16	c;
	uint16	d;
	char	delim;

	if (addr.find_first_not_of("0123456789.") != std::string::npos)
		throw ConfigError();
	if (ss >> a >> delim >> b >> delim >> c >> delim >> d)
	{
		if (a > 255 || b > 255 || c > 255)
			throw ConfigError();
		else if (false == ss.eof())
			throw ConfigError();
		ip = a << 24 | b << 16 | c << 8 | d;
		return (ip);
	}
	throw ConfigError();

}
