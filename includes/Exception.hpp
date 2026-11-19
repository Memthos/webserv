#ifndef EXCEPTIONS_HPP
# define EXCEPTIONS_HPP

# include <exception>
# include <string>

class Exception : public std::exception
{
	private:
		std::string	_error;
	public:
		Exception(const std::string &str);
		~Exception() throw();
		const char*	what() const throw();
};

#endif
