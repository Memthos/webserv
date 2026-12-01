#include <cstring>
#include <sstream>
#include <string>
#include <unistd.h>
#include <utility>
#include <sys/stat.h>
#include <time.h>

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

void	Request::SetCloseConnection(const bool value)
{
	_reqData.closeConnection = value;
}

void	Request::exec()
{
	if (NULL == _requestFn)
	{
		SendSpecialRequest(501);
		getClient().setStatus((CLIENT_DISCONNECTED));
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
	catch (const int code)
	{
		SendSpecialRequest(code);
		if (false == _reqData.expect.GetValue().empty())
			_reqData.closeConnection = true;
		if (false == _reqData.closeConnection.GetValue())
		{
			try
			{
				ReadLeftData();
			}
			catch (const int code) {};
		}
	}
	if (true == _reqData.closeConnection.GetValue())
		getClient().setStatus((CLIENT_DISCONNECTED));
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

static void	CleanFilepath(std::string &path)
{
	while (path.find("//") != std::string::npos)
		path.erase(path.find("//"), 1);
}

static std::string	AddHeaderToReq(const std::string &line)
{
	std::string	data("HTTP_" + line);

	for (size_t i = 0; i < data.length(); ++i)
	{
		if (data[i] == '-')
			data[i] = '_';
		else if (std::isalpha(data[i]))
			data[i] = std::toupper(data[i]);
	}
	data.replace(data.find(": "), 2, "=");
	return (data);
}

void	Request::ParseRequestHeader(const std::string &data, const Server &server)
{
	CleanFilepath(_reqData.fullFilepath);
	CheckRealPath(_reqData.fullFilepath);
}

static std::string	GetDate()
{
	std::string	date;

	const std::string	days[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
	const std::string	months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

	time_t	timestamp = time(NULL);
	struct tm	time = *gmtime(&timestamp);

	date.append(days[time.tm_wday - 1] + ", ");
	date.append(time.tm_mday < 10 ? "0" + to_string(time.tm_mday) + " " : to_string(time.tm_mday) + " ");
	date.append(months[time.tm_mon] + " ");
	date.append(to_string(time.tm_year + 1900) + " ");
	date.append(time.tm_hour < 10 ? "0" + to_string(time.tm_hour) + ":" : to_string(time.tm_hour) + ":");
	date.append(time.tm_min < 10 ? "0" + to_string(time.tm_min) + ":" : to_string(time.tm_min) + ":");
	date.append(time.tm_sec < 10 ? "0" + to_string(time.tm_sec) + " " : to_string(time.tm_sec) + " ");
	date.append("GMT");

	return (date);
}

std::string	Request::BuildRequest(const std::string &body, const std::string &contentType, const int retCode)
{
	std::string	header = "HTTP/1.1 " + to_string(retCode) + " \r\n";
	header.append("Content-Type: " + contentType + "\r\n");
	header.append("Content-Length: " + to_string(body.length()) + "\r\n");
	header.append("Date: " + GetDate() + "\r\n");
	AddAdditionalHeaderFlags(header, retCode, body);
	header.append("\r\n");

	header.append(body);

	return (header);
}
