#include "Request.hpp"

Request::Request()
{
	_requestFn = NULL;
	return ;
}

Request::Request(const Client &client, const std::string &data, const Server &server)
{
	_client = client;
	_data = data;
	_server = server;
	_type = data.substr(0, 3);
	_requestFn = getRequestFnptr(_type);
	return ;
}

Request::Request(const Request &other)
{
	if (this != &other)
	{
		_server = other.getServer();
		_client = other.getClient();
		_data = other.getData();
		_type = other.getType();
		_requestFn = other.getRequestFn();
	}
	return ;
}

Request &Request::operator=(const Request &other)
{
	if (this != &other)
	{
		_server = other.getServer();
		_client = other.getClient();
		_data = other.getData();
		_type = other.getType();
		_requestFn = other.getRequestFn();
	}
	return (*this);
}

Request::~Request() {}

const Server		&Request::getServer() const
{
	return (_server);
}

const Client		&Request::getClient() const
{
	return (_client);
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

void	Request::exec()
{
	try
	{
		if (NULL == _requestFn)
			throw NullRequestPtrException();
		_requestFn(_client, _server, _data);
	}
	catch(const std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
	}
	return ;
}

const char *Request::NullRequestPtrException::what() const throw()
{
	return ("cannot execute request: is incomplete");
}

requestFnptr	getRequestFnptr(const std::string &name)
{
	(void)name;
	return (NULL);
}
