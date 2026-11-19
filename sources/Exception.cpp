#include "Exception.hpp"

__Exception::__Exception() : _error("error") {}

__Exception::__Exception(const char *str) : _error(str) {}

__Exception::__Exception(const std::string &str) : _error(str) {}

__Exception::~__Exception() throw() {}

const char*	__Exception::what() const throw()
{
	return (_error.c_str());
}
