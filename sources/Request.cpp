#include "Request.hpp"

Request::Request()
{
	_type = "";
	_request = NULL;
	return ;
}

Request::Request(const std::string type, requestptr request)
{
	_type = type;
	_request = request;
	return ;
}

Request::Request(const Request &other)
{
	if (this != &other)
	{
		_type = other.getType();
		_request = other.getRequest();
	}
	return ;
}

Request &Request::operator=(const Request &other)
{
	if (this != &other)
	{
		_type = other.getType();
		_request = other.getRequest();
	}
	return (*this);
}

Request::~Request() {}

const std::string	&Request::getType() const
{
	return (_type);
}

const requestptr	&Request::getRequest() const
{
	return (_request);
}

void	Request::exec(const Client &client, const Server &server, const std::string data)
{
	try
	{
		if (NULL == _request)
			throw ;
		_request(client, server, data);
	}
	catch(const std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
	}
	return ;
}

const char *Request::NullRequestPtrException::what() const throw()
{
	return ("cannot execute request: function pointer is NULL");
}

