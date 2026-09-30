#ifndef EXCEPTIONS_HPP
# define EXCEPTIONS_HPP

# include <exception>
# include <string>

class ConfigError : public std::exception
{
	private:
		std::string	_error;
	public:
		ConfigError(const std::string &str);
		~ConfigError() throw();
		const char*	what() const throw();
};

#endif
