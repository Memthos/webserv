#include <sstream>
#include <unistd.h>

#include "Request.hpp"
#include "Client.hpp"
#include "Server.hpp"
#include "utils.hpp"

Request::Request(Client &client, Server &server)
{
	_client = &client;
	_data = client.getData();
	_server = &server;
	if (getData().find_first_of(' ') != std::string::npos)
		_type = getData().substr(0, getData().find_first_of(' '));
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

Client		&Request::getClient() const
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

void	Request::clearData()
{
	_data.clear();
	return ;
}

void	Request::exec()
{
	if (NULL == _requestFn)
	{
		BuildErrorRequestBody(501);
		return ;
	}
	try
	{
		ParseRequestHeader(getData(), getServer());
		// Update data
		while (_server->getLastReceivedBytes() >= BUFFER_SIZE)
			_server->Receive(getClient());
		_data.append(getClient().getData());
		getClient().clearData();
		(this->*_requestFn)(_client, _server, _data);
	}
	catch(const int code)
	{
		BuildErrorRequestBody(code);
	}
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

void	Request::ParseRequestHeader(const std::string &data, const Server &server)
{
	std::stringstream	ss(data);
	std::string			curLine;

	std::getline(ss, curLine);
	_data.erase(0, _data.find('\n'));
	_reqStartLine = GetReqStartLine(curLine);

	std::getline(ss, curLine);
	_data.erase(0, _data.find('\n'));
	if (0 != curLine.compare("Host: " + iptos(server.getAddress()) + ":" + to_string(server.getPort()) + "\r"))
		throw 400;

	size_t	index = 0;
	_validLocation = NULL;
	for (; index < server.getConfig().locations.size(); index++)
	{
		if (IsValidLocation(server.getConfig().locations.at(index), _reqStartLine.first))
			break ;
	}
	if (index == server.getConfig().locations.size())
		throw 404;
	_validLocation = &server.getConfig().locations.at(index);

	if (false == IsMethodAllowed(server.getConfig().locations.at(index), "GET"))
		throw 405;

	std::string	reqContentType = "text/plain";
	std::string	reqContentLength = "0";
	while (std::getline(ss, curLine))
	{
		_data.erase(0, _data.find('\n'));
		if (0 == curLine.compare(0, 14, "Content-Type: "))
			reqContentType = curLine.substr(14);
		else if (0 == curLine.compare(0, 16, "Content-Length: "))
			reqContentLength = GetContentLength(curLine);
		else if (curLine == "\r\n")
			break ;
	}

	if (IsBodyTooLarge(reqContentLength, server))
		throw 413;

	_reqAnswerParams = GetReqAnswerParams(server.getConfig(), getvalidLocation(), _reqStartLine.first);
}
