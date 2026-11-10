#include <sstream>
#include <string>
#include <unistd.h>
#include <utility>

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
	_isAutoindex = false;
	_closeConnection = false;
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
		_reqStartLine = other._reqStartLine;
		_reqContentData = other._reqContentData;
		_reqAnswerParams = other._reqAnswerParams;
		_isAutoindex = other._isAutoindex;
		_closeConnection = other._closeConnection;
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
		_reqStartLine = other._reqStartLine;
		_reqContentData = other._reqContentData;
		_reqAnswerParams = other._reqAnswerParams;
		_isAutoindex = other._isAutoindex;
		_closeConnection = other._closeConnection;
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

const t_location	&Request::GetValidLocation() const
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
		if (false == GetValidLocation().redirection.first.empty())
			Redirection(_client, _server);
		else
			(this->*_requestFn)(_client, _server);
	}
	catch(const int code)
	{
		BuildErrorRequestBody(code);
		if (code == 413 || code == 400)
		{
			getClient().setStatus((CLIENT_DISCONNECTED));
			return ;
		}
		else
			ReadLeftData();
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
	if (0 != curLine.compare(0, 6, "Host: "))
		throw 400;

	std::string	confAddress = iptos(getServer().getAddress());
	if (0 != curLine.compare(0, confAddress.length(), confAddress))
	{
		if (confAddress == "127.0.0.1" || confAddress == "localhost")
		{
			if (0 != curLine.compare(6, 9, "127.0.0.1") && 0 != curLine.compare(6, 9, "localhost"))
				throw 400;
		}
		else
			throw 400;
	}
	curLine.erase(0, curLine.find_last_of(':') + 1);

	if (0 != curLine.compare(to_string(server.getPort()) + "\r"))
		throw 400;

	size_t	index = 0;
	_validLocation = NULL;
	for (; index < server.getConfig().locations.size(); index++)
	{
		// std::cout << "LOCATION: " << server.getConfig().locations.at(index).path << "|" << _reqStartLine.first << std::endl;
		if (IsValidLocation(server.getConfig().locations.at(index), _reqStartLine.first))
			break ;
	}
	if (index == server.getConfig().locations.size())
		throw 404;
	_validLocation = &server.getConfig().locations.at(index);

	if (false == IsMethodAllowed(GetValidLocation(), getType()))
		throw 405;

	_reqContentData = std::pair<std::string, std::string>("text/plain", "0");
	while (std::getline(ss, curLine))
	{
		_data.erase(0, _data.find('\n'));
		if (0 == curLine.compare(0, 14, "Content-Type: "))
			_reqContentData.first = curLine.substr(14);
		else if (0 == curLine.compare(0, 16, "Content-Length: "))
			_reqContentData.second = GetContentLength(curLine);
		else if (0 == curLine.compare("Connection: close\r"))
			_closeConnection = true;
		else if (curLine == "\r\n")
			break ;
	}

	if (IsBodyTooLarge(_reqContentData.second, server))
		throw 413;

	_reqAnswerParams = GetReqAnswerParams(server.getConfig(), GetValidLocation(), _reqStartLine.first);
}

std::string	Request::BuildRequest(const std::string &body, const std::string &contentType, const int retCode)
{
	std::string	header = "HTTP/1.1 " + to_string(retCode) + " \r\n";
	header.append("Content-Type: " + contentType + "\r\n");
	header.append("Content-Length: " + to_string(body.length()) + "\r\n");
	AddAdditionalHeaderFlags(header, retCode);
	header.append("\r\n");

	header.append(body);

	return (header);
}
