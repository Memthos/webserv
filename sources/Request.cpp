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

s_reqData::s_reqData() : contType(), contentLength(), transferEncoding(false), closeConnection(false), expect(), headers(), answerHeaders() {
	_reqSize = 0;
	_reqHeaderSize = 0;
	answerCode = 200;
	execCGI = false;
	autoindex = false;
}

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

static bool isHostHeaderValid(std::string &data)
{
	std::string	copy(data);
	std::stringstream	port;

	if (copy.compare(0, 6, "Host: "))
		return (false);

	if (false == std::isalnum(copy[6]) && copy[6] != '-' && copy[6] != '_')
		return (false);
	copy.erase(0, copy.find(':', 6));

	if (true == copy.empty())
		return (false);

	if (copy.find_first_of("0123456789") != 1)
		return (false);
	return (true);
}

static void	HostHeaderCheck(std::string &line, t_reqData &reqData, const Server &server)
{
	bool	is_syntax_valid = isHostHeaderValid(line);

	if (false == is_syntax_valid)
	{
		reqData.closeConnection = true;
		throw 400;
	}

	std::string	confAddress = iptos(server.getAddress());
	if (0 != line.compare(6, confAddress.length(), confAddress))
	{
		if (confAddress == "127.0.0.1" || confAddress == "localhost" || confAddress == "0.0.0.0")
		{
			if (0 != line.compare(6, 9, "127.0.0.1") && 0 != line.compare(6, 9, "localhost") && 0 != line.compare(6, 7, "0.0.0.0"))
			{
				reqData.closeConnection = true;
				throw (421);
			}
		}
	}
	line.erase(0, line.find(':', 6) + 1);

	if (0 != line.compare(to_string(server.getPort())))
	{
		reqData.closeConnection = true;
		throw (421);
	}
}

static bool	CheckHiddenFile(const std::string &str)
{
	std::string	filename = str.find('/') != std::string::npos ? str.substr(str.find_last_of('/') + 1) : str;

	if (filename[0] == '.')
		return (true);
	return (false);
}

bool	Request::FormateLine(std::stringstream &ss, std::string &line, t_reqData &reqData, std::string &data, const int code)
{
	data.erase(0, data.find('\n') + 1);

	if (!std::getline(ss, line))
	{
		reqData.closeConnection = true;
		throw code;
	}

	if (line == "\r")
		return (false);

	line.erase(line.length() - 1);

	return (true);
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

static void	GetReqHeaderSize(const std::string data, t_reqData &reqData, const std::string reqType)
{
	std::stringstream	ss(data);
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (curLine == "\r")
		{
			reqData._reqHeaderSize += 2;
			if (reqData._reqHeaderSize > 32768)
			{
				reqData.closeConnection = true;
				throw 431;
			}
			return ;
		}
		if (curLine[curLine.length() - 1] != '\r')
		{
			reqData.closeConnection = true;
			throw 400;
		}
		if (0 == curLine.compare(0, reqType.length(), reqType))
			continue ;

		if (curLine.find(':') == std::string::npos)
		{
			reqData.closeConnection = true;
			throw 400;
		}
		if (curLine.find(' ') < curLine.find(':'))
		{
			reqData.closeConnection = true;
			throw 400;
		}

		reqData._reqHeaderSize += curLine.length() + 1;
	}
	reqData.closeConnection = true;
	throw 400;
}

void	Request::ParseRequestHeader(const std::string &data, const Server &server)
{
	std::stringstream	ss(data);
	std::string			curLine;

	_reqData._reqSize = data.length();
	GetReqHeaderSize(data, _reqData, getType());

	FormateLine(ss, curLine, _reqData, _data, 400);
	GetReqStartLine(curLine);

	FormateLine(ss, curLine, _reqData, _data, 400);
	_reqData.headers.push_back(AddHeaderToReq(curLine));
	HostHeaderCheck(curLine, _reqData, server);

	while (FormateLine(ss, curLine, _reqData, _data, 400))
	{

		_reqData.headers.push_back(AddHeaderToReq(curLine));
		if (0 == curLine.compare(0, 14, "Content-Type: "))
		{
			if (true == _reqData.contType.GetIsSet())
			{
				_reqData.closeConnection = true;
				throw 400;
			}
			_reqData.contType.SetValue(curLine.substr(14));
		}
		else if (0 == curLine.compare(0, 16, "Content-Length: "))
		{
			if (true == _reqData.contentLength.GetIsSet())
			{
				_reqData.closeConnection = true;
				throw 400;
			}
			GetContentLength(curLine.substr(16));
		}
		else if (0 == curLine.compare("Connection: close"))
		{
			if (true == _reqData.closeConnection.GetIsSet())
			{
				_reqData.closeConnection = true;
				throw 400;
			}
			_reqData.closeConnection.SetValue(true);
		}
		else if (0 == curLine.compare(0, 19, "Transfer-Encoding: "))
		{
			if (true == _reqData.closeConnection.GetIsSet())
			{
				_reqData.closeConnection = true;
				throw 400;
			}
			if (0 == curLine.compare(19, 7, "chunked"))
				_reqData.transferEncoding.SetValue(true);
			else
			{
				_reqData.closeConnection = true;
				throw 501;
			}
		}
		else if (0 == curLine.compare(0, 8, "Expect: "))
		{
			if (true == _reqData.expect.GetIsSet() || curLine.length() < 11)
			{
				_reqData.closeConnection = true;
				throw 400;
			}
			_reqData.expect.SetValue(curLine.substr(8, 3));
			if (_reqData.expect.GetValue().find_first_not_of("0123456789") != std::string::npos)
			{
				_reqData.closeConnection = true;
				throw 400;
			}
		}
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

	if (true == _reqData.contentLength.GetIsSet() && true == _reqData.transferEncoding.GetValue())
	{
		_reqData.closeConnection = true;
		throw 400;
	}
	else if (getType() == "POST" && false == _reqData.contentLength.GetIsSet() && false == _reqData.transferEncoding.GetValue())
	{
		_reqData.closeConnection = true;
		throw 411;
	}

	if (IsBodyTooLarge(_reqData.contentLength.GetValue(), server))
	{
		_reqData.closeConnection = true;
		throw 413;
	}

	if (CheckHiddenFile(_reqData.wantedFile))
		throw 404;

	GetReqCompletePath(server.getConfig(), GetValidLocation(), _reqData.wantedFile);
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
