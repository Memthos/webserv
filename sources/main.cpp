#include <iostream>

#include "Manager.hpp"
#include "types.hpp"

int	main(int ac, char **av)
{
	try
	{
		Manager	manager;
		Server	serv(ac > 1 ? av[1] : "default");

		manager.addServer(&serv);
		manager.runServers();
	}
	catch (std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
	}
	return (SUCCESS);
}
