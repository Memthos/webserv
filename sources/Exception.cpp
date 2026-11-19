#include "Exception.hpp"

Exception::Exception(const std::string &str) : _error(str) {}

Exception::~Exception() throw() {}

const char*	Exception::what() const throw()
{
	return (_error.c_str());
}
