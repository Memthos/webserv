#include "Exceptions.hpp"

ConfigError::ConfigError(const std::string &str) : _error(str) {}

ConfigError::~ConfigError() throw() {}

const char*	ConfigError::what() const throw()
{
	return (_error.c_str());
}
