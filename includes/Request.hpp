#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <iostream>
# include <string>
# include <exception>
# include <sys/types.h>
# include <sys/stat.h>

# include "Server.hpp"
# include "Client.hpp"

class	Server;
class	Request;

typedef void (Request::*requestFnptr)(const Client*, const Server*, const std::string &);

class Request
{
	private:
		Request();

		const Server	*_server;
		const Client	*_client;
		std::string		_data;
		std::string		_type;
		requestFnptr	_requestFn;
	public:
		Request(const Client &client, const Server &server, const std::string &type);
		Request(const Request &other);
		Request &operator=(const Request &other);
		~Request();

		const Server		&getServer() const;
		const Client		&getClient() const;
		const std::string	&getData() const;
		const std::string	&getType() const;
		const requestFnptr	&getRequestFn() const;

		void	exec();

		void	Get(const Client *client, const Server *server, const std::string &data);

		class NullRequestPtrException : public std::exception
		{
			const char *what() const throw();
		};
};

requestFnptr	getRequestFnptr(const std::string &name);

#endif
