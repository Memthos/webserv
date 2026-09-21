#include "Server.hpp"

static t_location	parse_location(std::ifstream &file, const std::string &path)
{
	t_location	location;
	if (file.is_open())
		(void)path;
	return (location);
}

static std::map<uint16, std::string>	parse_error_page()
{
	std::map<uint16, std::string>	pages;

	return (pages);
}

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

s_config::s_config()
{
	address = INADDR_ANY;
	port = 0;
	servername = "localhost";
	client_max_body_size = 1024;
}

s_config::s_config(const std::string &config_name)
{
	std::ifstream				file(config_name.c_str());
	std::vector<std::string>	splitted;
	std::string					line;
	bool						in_config = false;

	if (false == file.is_open())
	{
		error = true;
		return ;
	}
	while (std::getline(file, line))
	{
		if (line.empty())
			continue ;
		else if (line.find_first_of("{};") == std::string::npos)
			break ;
		splitted = split(line[line.length() - 1] == ';' ? line.erase(line.length() - 1) : line);
		if (splitted.size() == 1 && splitted.front() == "}" && true == in_config)
			return ;
		else if (splitted.size() > 1 && splitted.back() == "{")
		{
			if (splitted.front() == "server" && splitted.size() == 2)
			{
				in_config = true;
				continue ;
			}
			if (splitted.front() == "location" && splitted.size() == 3 && true == in_config)
				locations.push_back(parse_location(file, splitted.at(1)));
		}
		else if (true == in_config)
		{
			if (splitted.front() == "listen" && splitted.size() == 2)
			{
				std::stringstream	ss(splitted.at(1));
				if (ss >> port)
					throw ConfigError();
			}
			else if (splitted.front() == "host" && splitted.size() == 2)
				address = stoip(splitted.at(1));
			else if (splitted.front() == "server_name" && splitted.size() == 2)
				servername = splitted.at(1);
			else if (splitted.front() == "error_page" && splitted.size() > 2)
			{
				std::map<uint16, std::string>	tmp = parse_error_page();
				error_page.insert(tmp.begin(), tmp.end());
			}
			else if (splitted.front() == "client_max_body_size" && splitted.size() == 2)
				client_max_body_size = 1024;
			else if (splitted.front() == "root" && splitted.size() == 2)
				servername = splitted.at(1);
			else if (splitted.front() == "index" && splitted.size() == 2)
				servername = splitted.at(1);
			else
				break ;
		}
	}
	throw ConfigError();
}

const char*	ConfigError::what() const throw()
{
	return ("Error in config");
}
