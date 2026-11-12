#ifndef MANAGER_HPP
# define MANAGER_HPP

# include <vector>
# include "Server.hpp"

class Manager
{
	private:
		std::vector<Server&> _servers;
	public:
		Manager();
		~Manager();

		void	addServer(Server &server);
		void	removeServer(const Server &server);
		void	runServers();
};

#endif
