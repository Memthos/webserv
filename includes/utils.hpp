#ifndef UTILS_HPP
# define UTILS_HPP

# include <string>
# include <sstream>
# include <vector>
# include <map>
# include "types.hpp"

std::string	iptos(uint32 addr);

uint32		stoip(std::string addr);

template<typename T>
std::ostream &operator<<(std::ostream &os, const std::vector<T> &vec)
{
	typename std::vector<T>::const_iterator	vecIt = vec.begin();
	os << "[ ";
	while (vecIt < vec.end())
	{
		os << vecIt->fd;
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

#endif
