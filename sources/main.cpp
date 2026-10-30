#include <iostream>

#include "Server.hpp"
#include "types.hpp"

// nc -N 127.0.0.1 6969

int	main(int ac, char **av)
{
	try
	{
		Server	serv(ac > 1 ? av[1] : "default");
		if (SUCCESS != serv.Run())
			return (FAILURE);
	}
	catch (std::exception &e)
	{
		std::cout << e.what() << std::endl;
	}
	return (SUCCESS);
}
