#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <iostream>
# include <string>
# include <exception>

# include "Server.hpp"
# include "Client.hpp"

typedef void (*requestptr)(const Client&, const Server&, const std::string);

class Request
{
	private:
		std::string	_type;
		requestptr	_request;
		Client		_client;
	public:
		Request();
		Request(const std::string type, Client &client, requestptr request);
		Request(const Request &other);
		Request &operator=(const Request &other);
		~Request();

		const std::string	&getType() const;
		const requestptr	&getRequest() const;
		const Client		&getClient() const;

		void	exec(const std::string data, const Server& server);

		class NullRequestPtrException : public std::exception
		{
			const char *what() const throw();
		};
};

#endif
