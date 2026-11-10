#include <sstream>
#include <fstream>

#include "Parser.hpp"
#include "Server.hpp"
#include "Exceptions.hpp"
#include "utils.hpp"

s_location::s_location()
{
	allow_methods.push_back("GET");
	client_max_body_size = std::make_pair(false, 1024);
}

static void	ParseLocationExtensions(t_location &loc, const std::string &input, size_t &line_nb)
{
	if (loc.path != "~")
		throw ConfigError("Wrong path for location at line:" + to_string(line_nb));
	if (0 != input.compare(0, 2, ".(") || input[input.length() - 1] != ')')
		throw ConfigError("Wrong path for location at line:" + to_string(line_nb));

	std::string	ext = ".";
	for (size_t i = 2; i < input.length(); i++)
	{
		if (input[i] != '|' && input[i] != ')')
				ext.push_back(input[i]);
		else
		{
			if (true == ext.empty())
				throw ConfigError("Wrong extension for location at line:" + to_string(line_nb));
			loc.extensions.push_back(ext);
			if (input[i] == ')')
				break ;
			ext = ".";
		}
	}
}

static t_location	parse_location(std::ifstream &file, const std::vector<std::string> &in, size_t &line_nb)
{
	t_location					location;
	std::vector<std::string>	splitted;
	std::string					line;

	location.path = in.at(1);
	if (in.size() == 4)
		ParseLocationExtensions(location, in.at(2), line_nb);

	while (std::getline(file, line))
	{
		++line_nb;

		if (line.empty())
			continue ;

		if (line.find_first_of("};") == std::string::npos)
			throw ConfigError("Missing symbol at end of line: " + to_string(line_nb));

		splitted = split(line[line.length() - 1] == ';' ? line.erase(line.length() - 1) : line);
		if (splitted.size() == 1 && splitted.front() == "}")
			return (location);

		if (splitted.front() == "allow_methods" && splitted.size() > 1)
		{
			location.allow_methods.clear();
			for (std::size_t i = 1; i < splitted.size(); i++)
				location.allow_methods.push_back(splitted.at(i));
		}

		else if (splitted.front() == "return" && splitted.size() == 3)
		{
			std::stringstream	ss(splitted.at(1));
			int					code;
			if (ss >> code)
			{
				if (false == ss.eof())
					throw ConfigError("Error at end of line: " + to_string(line_nb));
				location.redirection = std::make_pair(splitted.at(2), code);
				continue ;
			}
			throw ConfigError("Overflow at line: " + to_string(line_nb));
		}

		else if (splitted.front() == "root" && splitted.size() == 2)
			location.root = splitted.at(1);

		else if (splitted.front() == "autoindex" && splitted.size() == 2)
		{
			if (splitted.at(1) == "on")
				location.autoindex = true;
			else if (splitted.at(1) == "off")
				location.autoindex = false;
			else
				throw ConfigError("Wrong parameter at line: " + to_string(line_nb));
		}

		else if (splitted.front() == "client_max_body_size" && splitted.size() == 2)
		{
			std::stringstream	ss(splitted.at(1));
			if (ss >> location.client_max_body_size.second)
			{
				if (false == ss.eof())
					throw ConfigError("Error at end of line: " + to_string(line_nb));
				location.client_max_body_size.first = true;
				continue ;
			}
			throw ConfigError("Overflow at line: " + to_string(line_nb));
		}

		else if (splitted.front() == "index" && splitted.size() == 2)
			location.index = splitted.at(1);

		else if (splitted.front() == "sendfile" && splitted.size() > 1)
		{
			if (splitted.at(1) == "on" && splitted.size() == 3)
				location.sendfile = std::make_pair(splitted.at(2), true);
			else if (splitted.at(1) == "off" && (splitted.size() == 2 || splitted.size() == 3))
				location.sendfile = std::make_pair(splitted.size() == 2 ? "" : splitted.at(2), false);
			else
				throw ConfigError("Wrong parameter at line: " + to_string(line_nb));
		}

		else if (splitted.front() == "cgi_pass" && splitted.size() == 2)
				location.fast_cgi = splitted.at(1);

		else
			throw ConfigError("No corresponding parameter was found at line: " + to_string(line_nb));
	}
	throw ConfigError("Couldn't create location section");
}

s_config::s_config()
{
	address = INADDR_ANY;
	port = 0;
	servername = "localhost";
	client_max_body_size = std::make_pair(false, 1024);
}

void	Server::Parser(const std::string &config_name)
{
	size_t						line_nb = 0;
	std::ifstream				file(config_name.c_str());
	std::vector<std::string>	splitted;
	std::string					line;
	bool						in_config = false;

	if (false == file.is_open())
		throw ConfigError("Failed to open config file");

	while (std::getline(file, line))
	{
		++line_nb;

		if (line.empty())
			continue ;

		if (line.find_first_of("{};") == std::string::npos)
			throw ConfigError("Missing symbol at end of line: " + to_string(line_nb));

		splitted = split(line[line.length() - 1] == ';' ? line.erase(line.length() - 1) : line);
		if (splitted.size() == 1 && splitted.front() == "}" && true == in_config)
			return ;

		if (splitted.size() > 1 && splitted.back() == "{")
		{
			if (splitted.front() == "server" && splitted.size() == 2)
				in_config = true;
			else if (splitted.front() == "location" && (splitted.size() == 3 || splitted.size() == 4) && true == in_config)
			{
				t_location	loc = parse_location(file, splitted, line_nb);
				if (0 == loc.path.compare("/"))
					_config.locations.push_back(loc);
				else
					_config.locations.insert(_config.locations.begin(), loc);
			}
		}

		else if (true == in_config)
		{
			if (splitted.front() == "listen" && splitted.size() == 2)
			{
				std::stringstream	ss(splitted.at(1));
				if (ss >> _config.port)
				{
					if (false == ss.eof())
						throw ConfigError("Error at end of line: " + to_string(line_nb));
					continue ;
				}
				throw ConfigError("Overflow at line: " + to_string(line_nb));
			}

			else if (splitted.front() == "host" && splitted.size() == 2)
				_config.address = stoip(splitted.at(1), line_nb);

			else if (splitted.front() == "server_name" && splitted.size() == 2)
				_config.servername = splitted.at(1);

			else if (splitted.front() == "error_page" && splitted.size() >= 3 && splitted.size() % 2)
			{
				size_t	i = 1;
				for (; i < splitted.size() - 1; i += 2)
				{
					std::stringstream	ss(splitted.at(i));
					uint16				value;

					if (ss >> value)
					{
						if (false == ss.eof())
							throw ConfigError("Error at end of line: " + to_string(line_nb));
						_config.error_page.insert(std::make_pair(value, splitted.at(i + 1)));
						continue ;
					}
					throw ConfigError("Overflow at line: " + to_string(line_nb));
				}
			}

			else if (splitted.front() == "client_max_body_size" && splitted.size() == 2)
			{
				std::stringstream	ss(splitted.at(1));
				if (ss >> _config.client_max_body_size.second)
				{
					if (false == ss.eof())
						throw ConfigError("Error at end of line: " + to_string(line_nb));
					_config.client_max_body_size.first = true;
					continue ;
				}
				throw ConfigError("Overflow at line: " + to_string(line_nb));
			}

			else if (splitted.front() == "root" && splitted.size() == 2)
				_config.root = splitted.at(1);

			else if (splitted.front() == "index" && splitted.size() == 2)
				_config.index = splitted.at(1);

			else
				throw ConfigError("No corresponding parameter was found at line: " + to_string(line_nb));
		}
	}
	throw ConfigError("Couldn't create server section");
}
