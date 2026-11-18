#include <cstring>
#include <sstream>
#include <string>
#include <unistd.h>
#include <utility>
#include <sys/stat.h>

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
	_reqData = (t_reqData){0, 0, "", "", "", "", "", "", "", 200, false, false};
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
		_reqData = other._reqData;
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
		_reqData = other._reqData;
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
		SendErrorRequest(501);
		return ;
	}
	try
	{
		ParseRequestHeader(getData(), getServer());
		if (true == GetValidLocation().redirection.GetIsSet())
			Redirection(_client, _server);
		else
			(this->*_requestFn)(_client, _server);
	}
	catch(const int code)
	{
		SendErrorRequest(code);
		if (true == _reqData.closeConnection)
			getClient().setStatus((CLIENT_DISCONNECTED));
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

static void	HostHeaderCheck(std::string &line, t_reqData &reqData, const Server &server)
{
	if (0 != line.compare(0, 6, "Host: ") || line.find(':', 6) == std::string::npos)
	{
		reqData.closeConnection = true;
		throw 400;
	}
	line.erase(0, 6);

	std::string	confAddress = iptos(server.getAddress());
	if (0 != line.compare(6, confAddress.length(), confAddress))
	{
		if (confAddress == "127.0.0.1" || confAddress == "localhost" || confAddress == "0.0.0.0")
		{
			if (0 != line.compare(0, 10, "127.0.0.1:") && 0 != line.compare(0, 10, "localhost:") && 0 != line.compare(0, 8, "0.0.0.0:"))
			{
				reqData.closeConnection = true;
				throw 400;
			}
		}
	}
	line.erase(0, line.find(':') + 1);

	if (0 != line.compare(to_string(server.getPort())))
	{
		reqData.closeConnection = true;
		throw 400;
	}
}

static bool	CheckHiddenFile(const std::string &str)
{
	std::string	filename = str.find('/') != std::string::npos ? str.substr(str.find_last_of('/') + 1) : str;

	if (filename[0] == '.')
		return (true);
	return (false);
}

static bool	FormateLine(std::stringstream &ss, std::string &line, t_reqData &reqData, std::string &reqBody)
{
	if (!std::getline(ss, line))
	{
		reqData.closeConnection = true;
		throw 400;
	}

	if (line == "\r")
		return (false);

	if (line[line.length() - 1] != '\r')
	{
		reqData.closeConnection = true;
		throw 400;
	}
	line.erase(line.length() - 1);

	reqData._reqHeaderSize += line.length() + 2;

	reqBody.erase(0, reqBody.find('\n') + 1);

	return (true);
}

static void	CheckRealPath(const std::string &str)
{
	std::vector<std::string>	spllitedPath = split(str, '/');
	std::vector<std::string>	curPath;

	for (size_t i = 0; i < spllitedPath.size(); ++i)
	{
		if (true == spllitedPath.at(i).empty() || spllitedPath.at(i) == ".")
			continue ;
		else if (spllitedPath.at(i) == "..")
		{
			if (true == curPath.empty())
				throw 403;
			curPath.pop_back();
		}
		else
			curPath.push_back(spllitedPath.at(i));
	}
}

void	Request::ParseRequestHeader(const std::string &data, const Server &server)
{
	std::stringstream	ss(data);
	std::string			curLine;

	_reqData._reqStartSize = data.length();

	FormateLine(ss, curLine, _reqData, _data);
	GetReqStartLine(curLine);

	FormateLine(ss, curLine, _reqData, _data);
	HostHeaderCheck(curLine, _reqData, server);

	std::vector<std::string>	viewedParams;

	while (FormateLine(ss, curLine, _reqData, _data))
	{
		if (0 == curLine.compare(0, 14, "Content-Type: "))
			_reqData.contType = curLine.substr(14);
		else if (0 == curLine.compare(0, 16, "Content-Length: "))
			GetContentLength(curLine.substr(16));
		else if (0 == curLine.compare("Connection: close"))
			_reqData.closeConnection = true;
	}

	size_t	index = 0;
	_validLocation = NULL;
	for (; index < server.getConfig().locations.size(); index++)
	{
		if (IsValidLocation(server.getConfig().locations.at(index), _reqData.wantedFile))
			_validLocation = &server.getConfig().locations.at(index);
	}
	if (NULL == _validLocation)
		throw 404;

	if (false == IsMethodAllowed(GetValidLocation(), getType()))
		throw 405;

	if (false == _reqData.contLen.empty() && false == _reqData.transEncod.empty())
	{
		_reqData.closeConnection = true;
		throw 400;
	}
	else if (getType() == "POST" && true == _reqData.contLen.empty() && true == _reqData.transEncod.empty())
	{
		_reqData.closeConnection = true;
		throw 411;
	}

	if (IsBodyTooLarge(_reqData.contLen, server))
	{
		_reqData.closeConnection = true;
		throw 413;
	}

	if (CheckHiddenFile(_reqData.wantedFile))
		throw 404;

	GetReqAnswerParams(server.getConfig(), GetValidLocation(), _reqData.wantedFile);

	CheckRealPath(_reqData.fullFilepath);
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
