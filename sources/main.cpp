#include "webserv.hpp"
#include "Server.hpp"

// nc 127.0.0.1 6969

int	main(int ac, char **av)
{
	Server	serv(0x7f000001, 6969, ac > 1 ? av[1] : "default");

	serv.Run();
	return (0);
}
