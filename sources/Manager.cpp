#include <iostream>
#include <algorithm>
#include "Manager.hpp"

std::vector<Server>	Manager::_servers;

bool	Manager::stopRequested = false;

void	Manager::addServer(Server &server)
{
	_servers.push_back(server);
	return ;
}

void	Manager::killServers()
{
	for (size_t index = 0; index < _servers.size(); ++index)
		_servers[index].Stop();
	return ;
}

void	Manager::runServers()
{
	while (true)
	{
		if (stopRequested)
			return ;
		for (size_t index = 0; index < _servers.size(); ++index)
		{
			try
			{
				_servers[index].update();
			}
			catch (const std::exception &e)
			{
				std::cerr << "Error: " << e.what() << std::endl;
			}
		}
	}
	return ;
}
