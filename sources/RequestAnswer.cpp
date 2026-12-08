#include <unistd.h>
#include <sstream>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

std::string Request::GetFileType(const std::string &filepath)
{
	const std::pair<std::string, std::string>	extensions[] = {
		std::pair<std::string, std::string>("png", "image/png"),
		std::pair<std::string, std::string>("jpg", "image/jpg"),
		std::pair<std::string, std::string>("ico", "image/x-icon"),
		std::pair<std::string, std::string>("css", "text/css"),
		std::pair<std::string, std::string>("js", "text/javascript"),
		std::pair<std::string, std::string>("woff", "text/woff"),
		std::pair<std::string, std::string>("woff2", "text/woff2"),
		std::pair<std::string, std::string>("html", "text/html")};

	if (_autoindex)
		return ("text/html");
	else if (filepath.find('.') == std::string::npos)
		return ("text/plain");
	std::string	ext = filepath.substr(filepath.find_last_of('.') + 1);

	for (size_t i = 0; i < sizeof(extensions) / sizeof(extensions[0]); i++)
	{
		if (extensions[i].first == ext)
			return (extensions[i].second);
	}
	return ("text/plain");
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

void	Request::BuildHeaders(const int code, std::string &request, const std::string &body)
{
	request.append("Content-Type: " + _requestOutContentType + "\r\n");
	request.append("Content-Length: " + to_string(body.length()) + "\r\n");
	request.append("Date: " + GetDate() + "\r\n");

	if (code == 405)
	{
		request.append("Allow: ");
		for (size_t i = 0; i < GetValidLocation().allow_methods.GetValue().size(); i++)
		{
			request.append(GetValidLocation().allow_methods.GetValue().at(i));
			request.append(i < GetValidLocation().allow_methods.GetValue().size() - 1 ? ", " : "\r\n");
		}
	}

	if (true == _closeConnection)
		request.append("Connection: close\r\n");

	if ((code >= 300 && code <= 308) || (code == 201 && true == body.empty()))
		request.append("Location: " + _requestInFileRealPath + "\r\n");

	std::map<std::string, std::string>::const_iterator	it;
	for (it = _requestOutSpecialHeaders.begin(); it != _requestOutSpecialHeaders.end(); ++it)
		request.append(it->first + ": " + it->second + "\r\n");

	request.append("\r\n");
}

std::string	Request::BuildRequest(const int code, const std::string &body)
{
	std::string	request = "HTTP/1.1 " + to_string(code) + " \r\n";

	BuildHeaders(code, request, body);
	request.append(body);

	return (request);
}

void	Request::ParseSpecialHeaders()
{
	std::string	location = GetHeaderValue(_requestOutSpecialHeaders, "Location");
	std::string	status = GetHeaderValue(_requestOutSpecialHeaders, "Status");
	std::string	contentType = GetHeaderValue(_requestOutSpecialHeaders, "Content-Type");

	if (false == location.empty())
	{
		_requestInFileRealPath = location;
		_requestAnswerCode = 302;
		_requestOutSpecialHeaders.erase("Location");
	}
	if (false == status.empty())
	{
		if (status.find_first_not_of("0123456789") < 3)
		{
			_closeConnection = true;
			throw 502;
		}
		std::stringstream	ss(status);
		int					code;

		ss >> code;
		_requestAnswerCode = code;
		_requestOutSpecialHeaders.erase("Status");

	}
	if (false == contentType.empty())
	{
		_requestOutContentType = contentType;
		_requestOutSpecialHeaders.erase("Content-Type");
	}
}

void	Request::GetSpecialHeaders(std::string &body)
{
	if (true == body.empty())
		return ;

	std::stringstream	ss(body);
	std::string			curLine = body.substr(0, body.find('\n'));

	if (curLine.find('\r') == std::string::npos || curLine.find(':') == std::string::npos)
		return ;

	while (std::getline(ss, curLine))
	{
		body.erase(0, body.find('\n') + 1);

		if (0 == curLine.compare("\r"))
			return ;

		if (curLine[curLine.length() - 1] != '\r' || curLine.find(": ") == std::string::npos || curLine.find(" ") < curLine.find(":"))
			break ;

		curLine.erase(curLine.length() - 1);
		if (_requestOutSpecialHeaders.insert(ParseHeaderLine(curLine, getType())).second == false)
			break ;
	}
	_closeConnection = true;
	throw 502;
}

void	Request::SendRequest(const int code)
{
	std::string	body = "<!DOCTYPE html>\n<html>\n<body>\n\n<h1>" + to_string(code) + "</h1>\n\n</body>\n</html>";
	_requestOutContentType = "text/html";

	std::map<uint16_t, std::string>::const_iterator	error_page = getServer().getConfig().error_page.GetValue().find(code);

	if (code == 100 || (code >= 300 && code <= 308))
	{
		body.clear();
		_requestOutContentType = "text/plain";
	}
	else if (error_page != getServer().getConfig().error_page.GetValue().end())
	{
		std::string pagePath = getServer().getConfig().root.GetValue() + error_page->second;
		if (0 == access(pagePath.c_str(), R_OK))
		{
			body = GetFileData(pagePath);
			_requestOutContentType = GetFileType(error_page->second);
		}
	}

	SendRequest(code, body);
}

void	Request::SendRequest(const int code, std::string &body)
{
	_requestAnswerCode = code;

	GetSpecialHeaders(body);
	ParseSpecialHeaders();
	std::string	request = BuildRequest(_requestAnswerCode, body);
	if (!getServer().Send(getClient(), request))
		getClient().setStatus(CLIENT_DISCONNECTED);
}
