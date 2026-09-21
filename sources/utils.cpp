#include "utils.hpp"

std::string	iptos(unsigned int	addr)
{
	const unsigned int	ip_size = 4;
	std::string			ip;
	std::stringstream	ss(ip);

	for (unsigned int i = 0; i < ip_size; ++i)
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

	if (ss >> a >> delim >> b >> delim >> c >> delim >> d)
		ip = a << 24 | b << 16 | c << 8 | d;
	return (ip);
}
