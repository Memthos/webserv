#ifndef UTILS_HPP
# define UTILS_HPP

# include <string>
# include <sstream>
# include "types.hpp"

std::string	iptos(uint32 addr);

uint32		stoip(std::string addr);

#endif
