#ifndef EXCEPTIONS_HPP
# define EXCEPTIONS_HPP

# include <exception>
# include <string>
# include <cstring>
# include <cerrno>

# define ERROR(msg) (std::cerr << __FILE__"(l:" << __LINE__ << "): " << msg << ": " << strerror(errno) << std::endl)

# define Exception(msg) (__Exception(std::string(__FILE__": ") + msg + ": " + strerror(errno)))

class __Exception : public std::exception
{
	private:
		const std::string	_error;
	public:
		__Exception();
		__Exception(const char *str);
		__Exception(const std::string &str);
		~__Exception() throw();
		const char*	what() const throw();
};

class CloseConnection : public std::exception {};

#endif
