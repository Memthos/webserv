#include <iostream>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

Request::Request(const Client &client, Server &server, const std::string &type)
{
	_client = &client;
	_data = client.getData();
	_server = &server;
	_type = type;
	_requestFn = getRequestFnptr(_type);
	_validLocation = NULL;
	return ;
}

Request::Request(const Request &other)
{
	if (this != &other)
	{
		_server = &other.getServer();
		_client = &other.getClient();
		_data = other.getData();
		_type = other.getType();
		_requestFn = other.getRequestFn();
		_validLocation = other._validLocation;
	}
	return ;
}

Request &Request::operator=(const Request &other)
{
	if (this != &other)
	{
		_server = &other.getServer();
		_client = &other.getClient();
		_data = other.getData();
		_type = other.getType();
		_requestFn = other.getRequestFn();
		_validLocation = other._validLocation;
	}
	return (*this);
}

Request::~Request() {}

Server		&Request::getServer() const
{
	return (*_server);
}

const Client		&Request::getClient() const
{
	return (*_client);
}

const std::string	&Request::getData() const
{
	return (_data);
}

const std::string	&Request::getType() const
{
	return (_type);
}

const requestFnptr	&Request::getRequestFn() const
{
	return (_requestFn);
}

const t_location	&Request::getvalidLocation() const
{
	return (*_validLocation);
}


void	Request::exec()
{
	try
	{
		if (NULL == _requestFn)
			throw NullRequestPtrException();
		try
		{
			(this->*_requestFn)(_client, _server, _data);
		}
		catch(const int code)
		{
			BuildErrorRequestBody(code);
		}
	}
	catch(const std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
	}
	return ;
}

requestFnptr	Request::getRequestFnptr(const std::string &name)
{
	size_t index;
	const std::pair<std::string, requestFnptr>	requests[] = {
		std::pair<std::string, requestFnptr>("GET", &Request::Get),
		std::pair<std::string, requestFnptr>("POST", &Request::Post),
		std::pair<std::string, requestFnptr>("DELETE", &Request::Delete)};
	size_t	size = sizeof(requests) / sizeof(requests[0]);

	for (index = 0; index < size; ++index)
	{
		if (0 == requests[index].first.compare(name))
			break;
	}
	if (index >= size)
		return (NULL);
	return (requests[index].second);
}

const char *Request::NullRequestPtrException::what() const throw()
{
	return ("cannot execute request: is incomplete");
}
