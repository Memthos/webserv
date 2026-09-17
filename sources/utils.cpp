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

void	sigInterrupt(int sig)
{
	(void)sig;
}
