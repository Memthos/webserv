#include <iostream>

#include "Manager.hpp"
#include "types.hpp"

int	main(int ac, char **av)
{
	try
	{
		Server	serv(ac > 1 ? av[1] : "default");

		Manager::addServer(&serv);
		Manager::runServers();
	}
	catch (std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
	}
	return (SUCCESS);
}
