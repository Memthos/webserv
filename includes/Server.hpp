#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <map>
# include <vector>
# include <unistd.h>
# include <cstring>
# include <errno.h>

# include "IDevice.hpp"
# include "Client.hpp"
# include "utils.hpp"

typedef struct s_location
{
	std::vector<std::string>	allow_methods;
	std::string					redirection;
	std::string					root;
	bool						autoindex;
	std::string					index;
	std::map<bool, std::string>	sendfile;
}	t_location;

typedef struct s_config
{
	unsigned int						address;
	unsigned short int					port;
	std::string							servername;
	std::map<unsigned int, std::string>	error_page;
	unsigned int						client_max_body_size;
	std::string							root;
	std::string							index;
	std::vector<t_location>				locations;
}	t_config;

class Server : public IDevice
{
	private:
		t_config	config;
		void		SetupConfig(const std::string &config);
		int			GenerateSocket();
		int			BindSocket();
		int			Listen();

	public:
		Server();
		Server(unsigned int address, unsigned short int port, const std::string &config);
		~Server();

		int	Run();

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

#endif
