#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <fstream>
# include <map>
# include <vector>
# include <unistd.h>
# include <cstring>
# include <netdb.h>
# include <poll.h>
# include <cerrno>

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
	s_config();
	s_config(const std::string &config_name);

	bool								error;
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
		int			GenerateSocket();
		int			BindSocket();
		int			Listen();

	public:
		Server(const std::string &config_name);
		~Server();

		int	Run();

		int	Send(const std::string &data) const;
		int	Receive(const Client &client, std::string &data) const;

		unsigned int		getAddress() const;
		unsigned short int	getPort() const;
		int					getSocket() const;
};

#endif
