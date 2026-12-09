#include <iostream>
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
	while (!stopRequested)
	{
		std::vector<pollfd>	pfds;

		for (size_t index = 0; index < _servers.size(); ++index)
		{
			pfds.push_back((pollfd){_servers[index].getSocket(), POLLIN, 0});
			for (std::map<pid_t, CGI>::const_iterator it = _servers[index].getCGIs().begin(); it != _servers[index].getCGIs().end(); ++it)
			{
				pfds.push_back((pollfd){it->second.getInputfd(), POLLOUT, 0});
				pfds.push_back((pollfd){it->second.getOutputfd(), POLLIN, 0});
			}
			for (std::map<int, Client>::const_iterator it = _servers[index].getClients().begin(); it != _servers[index].getClients().end(); ++it)
				pfds.push_back((pollfd){it->second.getSocket(), POLLIN | POLLOUT, 0});
		}

		int	polled = poll(pfds.data(), pfds.size(), 0);
		if (polled < 0 || 0 == polled)
			continue;

		size_t	delta = 0;
		for (size_t index = 0; index < _servers.size(); ++index)
		{
			size_t	client_count = _servers[index].getClients().size();
			size_t	CGI_count = _servers[index].getCGIs().size();
			try
			{
				_servers[index].update(pfds.begin() + delta, CGI_count);
			}
			catch (const std::exception &e)
			{
				std::cerr << "Error: " << e.what() << std::endl;
			}
			delta += CGI_count * 2 + client_count + 1;
		}
	}
	return ;
}
