#include <sstream>
#include <fstream>
# include <stdint.h>

#include "Exception.hpp"
#include "utils.hpp"

std::string	iptos(uint32_t	addr)
{
	const uint32_t		ip_size = 4;
	std::string			ip;
	std::stringstream	ss(ip);

	for (uint32_t i = 0; i < ip_size; ++i)
	{
		ss << ((addr >> (24 - 8 * i)) & 0xFF);
		if (i < ip_size - 1)
			ss << ".";
	}
	ss >> ip;
	return (ip);
}

uint32_t		stoip(std::string addr)
{
	std::stringstream	ss(addr);
	uint32_t	ip = 0;
	uint8_t	a;
	uint8_t	b;
	uint8_t	c;
	uint8_t	d;
	char	delim;

	if (true == addr.empty() || addr.find_first_not_of("0123456789.") != std::string::npos)
		return (0);
	if (ss >> a >> delim >> b >> delim >> c >> delim >> d)
	{
		ip = a << 24 | b << 16 | c << 8 | d;
		return (ip);
	}
	return (0);
}

uint32_t		stoip(std::string addr, const size_t &line_nb)
{
	std::stringstream	ss(addr);
	uint32_t	ip = 0;
	uint16_t	a;
	uint16_t	b;
	uint16_t	c;
	uint16_t	d;
	char	delim;

	if (true == addr.empty() || addr.find_first_not_of("0123456789.") != std::string::npos)
		throw Exception("Invalid character at line: " + to_string(line_nb));
	if (ss >> a >> delim >> b >> delim >> c >> delim >> d)
	{
		if (a > 255 || b > 255 || c > 255)
			throw Exception("Overflow at line: " + to_string(line_nb));
		else if (false == ss.eof())
			throw Exception("Error at end of line: " + to_string(line_nb));
		ip = a << 24 | b << 16 | c << 8 | d;
		return (ip);
	}
	throw Exception("Overflow at line: " + to_string(line_nb));

}

std::vector<std::string>	split(const std::string &str, char delim)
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

std::string	to_string(size_t nb)
{
	std::ostringstream	s;

	s << nb;
	return (s.str());
}

std::string	GetFileData(const std::string &filepath)
{
	std::ifstream    	file;
	std::stringstream	ss_file;

	file.open(filepath.c_str());
	if (false == file.is_open())
		throw 500;
	ss_file << file.rdbuf();

	return (ss_file.str());
}

std::string	GetHeaderValue(const std::map<std::string, std::string> &map, const std::string &key)
{
	std::string	data;

	try
	{
		data = map.at(key);
	}
	catch (const std::exception &e) {}

	return (data);
}

std::ostream &operator<<(std::ostream &os, const struct pollfd &fds)
{
	os << "(" << fds.fd << ", " << fds.events << ", " << fds.revents <<  ")";
	return (os);
}
