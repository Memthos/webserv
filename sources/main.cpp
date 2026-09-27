#include "webserv.hpp"

// nc -N 127.0.0.1 6969
// then: ctrl+@ and ctrl+a-z for a packet size of 1 to 26 characters

int	main(int ac, char **av)
{
	try
	{
		Server	serv(ac > 1 ? av[1] : "default");
		serv.Run();
		serv.Stop();
	}
	catch (std::exception &e)
	{
		std::cout << e.what() << std::endl;
	}
	return (0);
}
