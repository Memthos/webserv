#include "Request.hpp"

Request::Request()
{
	_type = "";
	_request = NULL;
	_client = Client();
	return ;
}

Request::Request(const std::string type, Client &client, requestptr request)
{
	_type = type;
	_request = request;
	_client = client;
	return ;
}

Request::Request(const Request &other)
{
	if (this != &other)
	{
		_type = other.getType();
		_request = other.getRequest();
		_client = other.getClient();
	}
	return ;
}

Request &Request::operator=(const Request &other)
{
	if (this != &other)
	{
		_type = other.getType();
		_request = other.getRequest();
		_client = other.getClient();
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

const Client		&Request::getClient() const
{
	return (_client);
}

void	Request::exec(const std::string data, const Server &server)
{
	try
	{
		if (NULL == _request)
			throw ;
		_request(_client, server, data);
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

