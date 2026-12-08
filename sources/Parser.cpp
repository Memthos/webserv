#include <algorithm>
#include <cstddef>
#include <netinet/in.h>
#include <sstream>
#include <fstream>
#include <string>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <vector>

#include "Parser.hpp"
#include "Exception.hpp"
#include "utils.hpp"

static std::vector<std::string>	BuildDefaultMethod()
{
	std::vector<std::string>	data;
	data.push_back("GET");
	return (data);
}

s_config::s_config() : host(INADDR_ANY), listen(6969), index("index.html"), client_max_body_size(1024) {}

s_location::s_location() : allow_methods(BuildDefaultMethod()), autoindex(false), sendfile(false) {}

template <typename T>
static T	ParseNumber(const std::string &str, const size_t line_nb)
{
	if (true == str.empty() || str.find_first_not_of("0123456789") != std::string::npos)
		throw Exception("Invalid number at line: " + to_string(line_nb));

	std::stringstream	ss(str);
	T					value;

	if (!(ss >> value) || false == ss.eof())
		throw Exception("Number out of range at line: " + to_string(line_nb));

	return (value);
}

static void	CheckIsDirectory(const std::string &filepath, const std::string &locationPath)
{
	struct stat	st;

	if (stat(filepath.c_str(), &st) != 0)
		throw Exception("Error checking the root at: " + locationPath);
	else if (false == S_ISDIR(st.st_mode))
		throw Exception("Root at: "  + locationPath + " isn't a directory");
}

static void	ParseLocationExtensions(t_location &location, const std::string &input, const size_t line_nb)
{
	if (location.path.GetValue() != "~")
		throw Exception("Wrong path for location at line:" + to_string(line_nb));
	if (0 != input.compare(0, 2, ".(") || input[input.length() - 1] != ')')
		throw Exception("Wrong path for location at line:" + to_string(line_nb));

	std::vector<std::string>	data;
	std::string					ext = ".";

	for (size_t i = 2; i < input.length(); i++)
	{
		if (input[i] != '|' && input[i] != ')')
				ext.push_back(input[i]);
		else
		{
			if (true == ext.empty())
				throw Exception("Wrong extension for location at line:" + to_string(line_nb));
			data.push_back(ext);
			if (input[i] == ')')
				break ;
			ext = ".";
		}
	}
	location.extensions.SetValue(data);
}

static bool	FormateLine(std::ifstream &file, size_t &line_nb, std::vector<std::string> &formattedLine)
{
	std::string	line;

	while (std::getline(file, line))
	{
		++line_nb;

		if (line.find_first_not_of(" \t") == std::string::npos)
			continue ;

		const char	lastChar = line[line.length() - 1];

		if (lastChar != ';' && lastChar != '{' && lastChar != '}')
			throw Exception("Missing symbol at end of line: " + to_string(line_nb));

		if (lastChar == ';')
			line.erase(line.length() - 1);

		formattedLine = split(line);
		if (true == formattedLine.empty())
			throw Exception("No instruction at line: " + to_string(line_nb));

		return (true);
	}
	return (false);
}

static void	AllowMethodsHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (true == location.allow_methods.GetIsSet())
		throw Exception("Duplicate parameter for allow_methods at line: " + to_string(line_nb));

	std::vector<std::string>	data;

	for (std::size_t i = 1; i < formattedLine.size(); i++)
	{
		const	std::string	method = formattedLine.at(i);

		if (method != "GET" && method != "POST" && method != "DELETE")
			throw Exception ("Unknown method used at line: " + to_string(line_nb));

		if (std::find(data.begin(), data.end(), method) != data.end())
			throw Exception ("Same method used multiple times at line: " + to_string(line_nb));

		data.push_back(method);
	}
	location.allow_methods.SetValue(data);
}

static void	RedirectionHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.redirection.GetIsSet())
		throw Exception("Duplicate parameter for return at line: " + to_string(line_nb));

	int	code = ParseNumber<int>(formattedLine.at(1), line_nb);
	if (code < 300 || code > 308)
		throw Exception("Wrong redirection code for return at line: " + to_string(line_nb));

	location.redirection.SetValue(std::pair<int, std::string>(code, formattedLine.at(2)));
}

static void	LocationRootHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.root.GetIsSet())
		throw Exception("Duplicate parameter for root at line: " + to_string(line_nb));

	CheckIsDirectory(formattedLine.at(1), location.path.GetValue());

	location.root.SetValue(formattedLine.at(1));
}

static void	AutoindexHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.autoindex.GetIsSet())
		throw Exception("Duplicate parameter for autoindex at line: " + to_string(line_nb));

	if (formattedLine.at(1) != "on" && formattedLine.at(1) != "off")
		throw Exception("Wrong parameter at line: " + to_string(line_nb));

	location.autoindex.SetValue(formattedLine.at(1) == "on" ? true : false);
}

static void	LocationClientMaxBodySizeHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.client_max_body_size.GetIsSet())
		throw Exception("Duplicate parameter for client_max_body_size at line: " + to_string(line_nb));

	uint32_t	size = ParseNumber<uint32_t>(formattedLine.at(1), line_nb);
	location.client_max_body_size.SetValue(size);
}

static void	LocationIndexHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.index.GetIsSet())
		throw Exception("Duplicate parameter for index at line: " + to_string(line_nb));

	location.index.SetValue(formattedLine.at(1));
}

static void	SendfileHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.sendfile.GetIsSet())
		throw Exception("Duplicate parameter for sendfile at line: " + to_string(line_nb));

	if (formattedLine.at(1) != "on" && formattedLine.at(1) != "off")
		throw Exception("Wrong parameter at line: " + to_string(line_nb));

	location.sendfile.SetValue(formattedLine.at(1) == "on" ? true : false);
}

static void	CGIPassHandler(t_location &location, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (location.cgi_pass.GetIsSet())
		throw Exception("Duplicate parameter for cgi_pass at line: " + to_string(line_nb));

	location.cgi_pass.SetValue(formattedLine.at(1));

	if (-1 == access(location.cgi_pass.GetValue().c_str(), F_OK))
		throw Exception("The given cgi_pass at location: " + location.path.GetValue() + " doesn't exist");
	else if (-1 == access(location.cgi_pass.GetValue().c_str(), X_OK))
		throw Exception("The given cgi_pass at location: " + location.path.GetValue() + " cannot be executed");

}

static void	ListenHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.listen.GetIsSet())
		throw Exception("Duplicate parameter for listen at line: " + to_string(line_nb));

	uint16_t	port = ParseNumber<uint16_t>(formattedLine.at(1), line_nb);
	config.listen.SetValue(port);
}

static void	HostHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.host.GetIsSet())
		throw Exception("Duplicate parameter for host at line: " + to_string(line_nb));

	uint32_t	ip = stoip(formattedLine.at(1), line_nb);
	config.host.SetValue(ip);
}

static void	ErrorPageHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.error_page.GetIsSet())
		throw Exception("Duplicate parameter for error_page at line: " + to_string(line_nb));

	std::map<uint16_t, std::string>	data;

	for (size_t i = 1; i < formattedLine.size() - 1; i += 2)
	{
		uint16_t	code = ParseNumber<uint16_t>(formattedLine.at(i), line_nb);
		data.insert(std::make_pair(code, formattedLine.at(i + 1)));
	}

	config.error_page.SetValue(data);
}

static void	ServerClientMaxBodySizeHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.client_max_body_size.GetIsSet())
		throw Exception("Duplicate parameter for client_max_body_size at line: " + to_string(line_nb));

	uint32_t	size = ParseNumber<uint32_t>(formattedLine.at(1), line_nb);
	config.client_max_body_size.SetValue(size);
}

static void	ServerRootHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.root.GetIsSet())
		throw Exception("Duplicate parameter for root at line: " + to_string(line_nb));

	CheckIsDirectory(formattedLine.at(1), "`server level`");

	config.root.SetValue(formattedLine.at(1));
}

static void	ServerIndexHandler(t_config &config, const std::vector<std::string> &formattedLine, const size_t line_nb)
{
	if (config.index.GetIsSet())
		throw Exception("Duplicate parameter for index at line: " + to_string(line_nb));

	config.index.SetValue(formattedLine.at(1));
}

static t_location	ParseLocation(std::ifstream &file, const std::vector<std::string> &configData, size_t &line_nb)
{
	t_location					location;
	std::vector<std::string>	formattedLine;

	location.path.SetValue(configData.at(1));

	if (configData.size() == 4)
		ParseLocationExtensions(location, configData.at(2), line_nb);

	while (FormateLine(file, line_nb, formattedLine))
	{
		if (formattedLine.size() == 1 && formattedLine.front() == "}")
			return (location);

		if (formattedLine.front() == "allow_methods" && formattedLine.size() > 1)
			AllowMethodsHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "return" && formattedLine.size() == 3)
			RedirectionHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "root" && formattedLine.size() == 2)
			LocationRootHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "autoindex" && formattedLine.size() == 2)
			AutoindexHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "client_max_body_size" && formattedLine.size() == 2)
			LocationClientMaxBodySizeHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "index" && formattedLine.size() == 2)
			LocationIndexHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "sendfile" && formattedLine.size() == 2)
			SendfileHandler(location, formattedLine, line_nb);
		else if (formattedLine.front() == "cgi_pass" && formattedLine.size() == 2)
			CGIPassHandler(location, formattedLine, line_nb);
		else
			throw Exception("No corresponding parameter was found at line: " + to_string(line_nb));
	}
	throw Exception("Couldn't create location section");
}

static bool	FindDuplicateLocations(const t_config &config, const t_location &loc)
{
	for (size_t i = 0; i < config.locations.size(); ++i)
	{
		std::string	newLocPath = loc.path.GetValue();
		std::string	curLocPath = config.locations.at(i).path.GetValue();

		if (newLocPath[newLocPath.length() - 1] == '/')
			newLocPath.erase(newLocPath.length() - 1);

		if (curLocPath[curLocPath.length() - 1] == '/')
			curLocPath.erase(curLocPath.length() - 1);

		if (newLocPath == curLocPath)
		{
			std::vector<std::string>	sortedNewLocExt(loc.extensions.GetValue());
			std::vector<std::string>	sortedCurLocExt(config.locations.at(i).extensions.GetValue());

			std::sort(sortedNewLocExt.begin(), sortedNewLocExt.end());
			std::sort(sortedCurLocExt.begin(), sortedCurLocExt.end());

			if (sortedNewLocExt != sortedCurLocExt)
				continue ;

			return (true);
		}
	}
	return (false);
}

static t_config	ParseConfig(std::ifstream &file, size_t &line_nb)
{
	t_config					config;
	std::vector<std::string>	formattedLine;


	while (FormateLine(file, line_nb, formattedLine))
	{
		if (formattedLine.size() == 1 && formattedLine.front() == "}")
			return (config);

		if ((formattedLine.size() == 3 || formattedLine.size() == 4) && formattedLine.front() == "location" && formattedLine.back() == "{")
		{
			t_location	loc = ParseLocation(file, formattedLine, line_nb);

			if (FindDuplicateLocations(config, loc))
				throw Exception("The config file contain duplicate locations");

			if (0 == loc.path.GetValue().compare("/"))
				config.locations.push_back(loc);
			else
				config.locations.insert(config.locations.begin(), loc);
		}
		else if (formattedLine.front() == "listen" && formattedLine.size() == 2)
			ListenHandler(config, formattedLine, line_nb);
		else if (formattedLine.front() == "host" && formattedLine.size() == 2)
			HostHandler(config, formattedLine, line_nb);
		else if (formattedLine.front() == "error_page" && formattedLine.size() >= 3 && formattedLine.size() % 2)
			ErrorPageHandler(config, formattedLine, line_nb);
		else if (formattedLine.front() == "client_max_body_size" && formattedLine.size() == 2)
			ServerClientMaxBodySizeHandler(config, formattedLine, line_nb);
		else if (formattedLine.front() == "root" && formattedLine.size() == 2)
			ServerRootHandler(config, formattedLine, line_nb);
		else if (formattedLine.front() == "index" && formattedLine.size() == 2)
			ServerIndexHandler(config, formattedLine, line_nb);
		else
			throw Exception("No corresponding parameter was found at line: " + to_string(line_nb));
	}
	throw Exception("Couldn't create server section");
}

void	CheckConfig(const t_config &config, std::vector<t_config> &configs)
{
	if (false == config.listen.GetIsSet())
		throw Exception("Listen isn't set in one of the configs");
	else if (false == config.root.GetIsSet())
		throw Exception("Root isn't set in one of the configs at server level");

	for (size_t i = 0; i < configs.size(); ++i)
	{
		if (config.listen.GetValue() == configs.at(i).listen.GetValue())
			throw Exception("Duplicate listen ports in configs");
	}

	for (size_t i = 0; i < config.locations.size(); i++)
	{
		for (size_t j = 0; j < config.locations.at(i).allow_methods.GetValue().size(); j++)
		{
			if (config.locations.at(i).allow_methods.GetValue().at(j) == "POST")
			{
				if (false == config.locations.at(i).cgi_pass.GetIsSet() && false == config.locations.at(i).sendfile.GetValue())
					throw Exception("There should be at least active sendfile or cgi_pass in the location: " + config.locations.at(i).path.GetValue());
			}
		}
	}
	return ;
}

std::vector<t_config>	Parser(const std::string &config_name)
{
	size_t						line_nb = 0;
	std::ifstream				file(config_name.c_str());
	std::vector<std::string>	formattedLine;
	std::vector<t_config>		configs;

	if (false == file.is_open())
		throw Exception("Failed to open config file");

	while (FormateLine(file, line_nb, formattedLine))
	{
		if (formattedLine.size() == 2 && formattedLine.front() == "server" && formattedLine.back() == "{")
		{
			t_config	conf = ParseConfig(file, line_nb);

			CheckConfig(conf, configs);
			configs.push_back(conf);
		}
		else
			throw Exception("No corresponding parameter was found at line: " + to_string(line_nb));
	}
	if (true == configs.empty())
		throw Exception("Couldn't create server config");
	return (configs);
}
