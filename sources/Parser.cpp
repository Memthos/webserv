#include "Server.hpp"

static std::vector<std::string>	split(const std::string &str, char delim = ' ')
{
	std::stringstream			ss(str);
	std::vector<std::string>	splitted;
	std::string					word;

	while (std::getline(ss, word, delim))
	{
		if (word.empty())
			continue ;
		else if (delim != '	' && word.find('	') != std::string::npos)
		{
			std::vector<std::string>	tmp = split(word, '	');
			splitted.insert(splitted.end(), tmp.begin(), tmp.end());
		}
		else
			splitted.push_back(word);
	}
	return (splitted);
}

static t_location	parse_location(std::ifstream &file, const std::string &in, size_t &line_nb)
{
	t_location					location;
	std::vector<std::string>	splitted;
	std::string					line;

	location.path = in;

	while (std::getline(file, line))
	{
		++line_nb;
		if (line.empty())
			continue ;
		else if (line.find_first_of("};") == std::string::npos)
			throw ConfigError("Missing symbol at end of line: " + to_string(line_nb));
		splitted = split(line[line.length() - 1] == ';' ? line.erase(line.length() - 1) : line);
		if (splitted.size() == 1 && splitted.front() == "}")
			return (location);
		else
		{
			if (splitted.front() == "allow_methods" && splitted.size() > 1)
			{
				for (std::size_t i = 1; i < splitted.size(); i++)
					location.allow_methods.push_back(splitted.at(i));
			}
			else if (splitted.front() == "return" && splitted.size() == 2)
				location.redirection = splitted.at(1);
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
			else if (splitted.front() == "index" && splitted.size() == 2)
				location.index = splitted.at(1);
			else if (splitted.front() == "sendfile" && splitted.size() > 1)
			{
				if (splitted.at(1) == "on" && splitted.size() == 3)
					location.sendfile.insert(std::make_pair(true, splitted.at(2)));
				else if (splitted.at(1) == "off" && splitted.size() == 2)
					location.sendfile.insert(std::make_pair(false, ""));
				else
					throw ConfigError("Wrong parameter at line: " + to_string(line_nb));
			}
			else if (splitted.front() == "cgi_pass" && splitted.size() == 2)
					location.fast_cgi = splitted.at(1);
			else
				throw ConfigError("No corresponding parameter was found at line: " + to_string(line_nb));
		}
	}
	throw ConfigError("Couldn't create location section");
}

s_config::s_config()
{
	address = INADDR_ANY;
	port = 0;
	servername = "localhost";
	client_max_body_size = 1024;
}

void	Server::DefaultParser()
{
	t_config	conf;

	_config.push_back(conf);
}

void	Server::Parser(const std::string &config_name)
{
	t_config					cur;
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
		else if (line.find_first_of("{};") == std::string::npos)
			throw ConfigError("Missing symbol at end of line: " + to_string(line_nb));
		splitted = split(line[line.length() - 1] == ';' ? line.erase(line.length() - 1) : line);
		if (splitted.size() == 1 && splitted.front() == "}" && true == in_config)
		{
			_config.push_back(cur);
			cur = s_config();
			in_config = false;
			continue ;
		}
		else if (splitted.size() > 1 && splitted.back() == "{")
		{
			if (splitted.front() == "server" && splitted.size() == 2)
			{
				in_config = true;
				continue ;
			}
			if (splitted.front() == "location" && splitted.size() == 3 && true == in_config)
				cur.locations.push_back(parse_location(file, splitted.at(1), line_nb));
		}
		else if (true == in_config)
		{
			if (splitted.front() == "listen" && splitted.size() == 2)
			{
				std::stringstream	ss(splitted.at(1));
				if (ss >> cur.port)
				{
					if (false == ss.eof())
						throw ConfigError("Error at end of line: " + to_string(line_nb));
					continue ;
				}
				throw ConfigError("Overflow at line: " + to_string(line_nb));
			}
			else if (splitted.front() == "host" && splitted.size() == 2)
				cur.address = stoip(splitted.at(1), line_nb);
			else if (splitted.front() == "server_name" && splitted.size() == 2)
				cur.servername = splitted.at(1);
			else if (splitted.front() == "error_page" && splitted.size() == 3)
			{
				std::stringstream	ss(splitted.at(1));
				uint16				value;
				if (ss >> value)
				{
					if (false == ss.eof())
						throw ConfigError("Error at end of line: " + to_string(line_nb));
					cur.error_page.insert(std::make_pair(value, splitted.at(2)));
					continue ;
				}
				throw ConfigError("Overflow at line: " + to_string(line_nb));
			}
			else if (splitted.front() == "client_max_body_size" && splitted.size() == 2)
			{
				std::stringstream	ss(splitted.at(1));
				if (ss >> cur.client_max_body_size)
				{
					if (false == ss.eof())
						throw ConfigError("Error at end of line: " + to_string(line_nb));
					continue ;
				}
				throw ConfigError("Overflow at line: " + to_string(line_nb));
			}
			else if (splitted.front() == "root" && splitted.size() == 2)
				cur.servername = splitted.at(1);
			else if (splitted.front() == "index" && splitted.size() == 2)
				cur.servername = splitted.at(1);
			else
				throw ConfigError("No corresponding parameter was found at line: " + to_string(line_nb));
		}
	}
	if (_config.empty())
		throw ConfigError("Couldn't create server section");
}

ConfigError::ConfigError(const std::string &str) : _error(str) {}

ConfigError::~ConfigError() throw() {}

const char*	ConfigError::what() const throw()
{
	return (_error.c_str());
}
