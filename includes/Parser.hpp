#ifndef PARSER_HPP
# define PARSER_HPP

# include <string>
# include <vector>
# include <map>

# include "types.hpp"

typedef struct s_location
{
	s_location();

	std::string						path;
	std::vector<std::string>		extensions;
	std::vector<std::string>		allow_methods;
	std::pair<std::string, int>		redirection;
	std::string						root;
	bool							autoindex;
	std::pair<bool, uint32>			client_max_body_size;
	std::string						index;
	std::pair<std::string, bool>	sendfile;
	std::string						fast_cgi;
}	t_location;

typedef struct s_config
{
	s_config();

	uint32							address;
	uint16							port;
	std::string						servername;
	std::map<uint16, std::string>	error_page;
	std::pair<bool, uint32>			client_max_body_size;
	std::string						root;
	std::string						index;
	std::vector<t_location>			locations;
}	t_config;

#endif
