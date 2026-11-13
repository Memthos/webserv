#ifndef MANAGER_HPP
# define MANAGER_HPP

# include <vector>
# include "Server.hpp"

class Manager
{
	private:
		static std::vector<Server*> _servers;
		Manager() {};
		~Manager() {};
	public:
		static void	addServer(Server *server);
		static void	removeServer(const Server *server);
		static void	runServers();
};

#endif
