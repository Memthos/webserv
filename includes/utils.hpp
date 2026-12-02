#ifndef UTILS_HPP
# define UTILS_HPP

# include <string>
# include <vector>
# include <map>
# include <iostream>
# include <poll.h>
# include <stdint.h>

std::string	iptos(uint32_t addr);

uint32_t		stoip(std::string addr, const size_t &line_nb);
uint32_t		stoip(std::string addr);

std::string	to_string(size_t nb);

std::vector<std::string>	split(const std::string &str, char delim = ' ');

std::string	GetFileData(const std::string &filepath);

std::string	GetHeaderValue(const std::map<std::string, std::string> &map, const std::string &key);

template<typename T>
std::ostream &operator<<(std::ostream &os, const std::vector<T> &vec)
{
	typename std::vector<T>::const_iterator	vecIt = vec.begin();
	os << "[ ";
	while (vecIt < vec.end())
	{
		os << *vecIt;
		if (vecIt + 1 < vec.end())
			os << ", ";
		++vecIt;
	}
	os << " ]";
	return (os);
}

template<typename K, typename V>
std::ostream	&operator<<(std::ostream &os, const std::map<K, V> &map)
{
	typename std::map<K, V>::const_iterator	mapIt = map.begin();
	os << "{\n";
	if (mapIt == map.end())
		os << "\t[  ]\n";
	while (mapIt != map.end())
	{
		os << "\t[ " << mapIt->first << ": " << mapIt->second << " ]\n";
		++mapIt;
	}
	os << "}";
	return (os);
}

std::ostream &operator<<(std::ostream &os, const struct pollfd &fds);

#endif
