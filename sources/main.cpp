#include <cstddef>
#include <iostream>
#include <vector>

#include "Manager.hpp"
#include "Parser.hpp"

int	main(int ac, char **av)
{
	if (ac != 2)
	{
		std::cerr << "Error: " << (ac < 2 ? "missing argument: configuration file" : "too much arguments") << std::endl;
		return (1);
	}
	try
	{
		std::vector<t_config>	configs;
		if (ac == 2)
			configs = Parser(av[1]);
		else
			configs.push_back(t_config());

		for (size_t i = 0; i < configs.size(); i++)
		{
			Server	serv(configs.at(i));
			Manager::addServer(serv);
		}
		Manager::runServers();
		Manager::killServers();
	}
	catch (std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		Manager::killServers();
	}
	return (0);
}
