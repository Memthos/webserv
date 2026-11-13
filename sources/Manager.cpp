#include <iostream>
#include <algorithm>
#include "Manager.hpp"

std::vector<Server*>	Manager::_servers;

void	Manager::addServer(Server *server)
{
	_servers.push_back(server);
	return ;
}

void	Manager::removeServer(const Server *server)
{
	std::vector<Server*>::iterator it = std::find(_servers.begin(), _servers.end(), server);
	if (_servers.end() == it)
		return ;
	_servers.erase(it);
	return ;
}

void	Manager::runServers()
{
	while (true)
	{
		for (size_t index = 0; index < _servers.size(); ++index)
		{
			try
			{
				_servers[index]->update();
			}
			catch (const std::exception &e)
			{
				std::cerr << "Error: " << e.what() << std::endl;
			}
		}
	}
	return ;
}
