#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

// static bool	FinishedReceiveTrailers(const std::string &str, t_reqData &reqData)
// {
// 	std::stringstream	ss(str);
// 	std::string			curLine;

// 	while (std::getline(ss, curLine))
// 	{
// 		if (curLine.find('\r') == std::string::npos || curLine.find(':') == 0)
// 		{
// 			reqData.closeConnection = true;
// 			throw 400;
// 		}
// 		if (curLine == "\r")
// 			return (true);
// 	}
// 	return (false);
// }

// void	Request::RemoveTransferEncodingTrailers()
// {
// 	time_t	timeout = time(NULL) + 3;

// 	while (false == FinishedReceiveTrailers(getData(), _reqData))
// 	{
// 		if (time(NULL) > timeout)
// 		{
// 			_reqData.closeConnection = true;
// 			throw 408;
// 		}
// 		_server->Receive(getClient());
// 		_data.append(getClient().getData());
// 		getClient().clearData();
// 	}

// 	std::stringstream	ss(getData());
// 	std::string			curLine;

// 	while (std::getline(ss, curLine))
// 	{
// 		if (0 == curLine.compare("\r"))
// 			break ;

// 		if (curLine.find(':') != std::string::npos)
// 			_data.erase(getData().find(curLine), curLine.length() + 1);
// 	}
// }

void	Request::ParseAnswerBody(std::string &data, t_reqData &reqData)
{
	std::stringstream	ss(data);
	std::string			curLine;
	std::string			location;
	std::string			status;

	if (true == data.empty() || data.substr(data.find('\n')).find('\r') == std::string::npos)
		return ;

	while (FormateLine(ss, curLine, reqData, data, 502))
	{
		if (curLine.find(':') == std::string::npos)
		{
			reqData.closeConnection = true;
			throw 502;
		}
		if (0 == curLine.compare(0, 14, "Content-Type: "))
			reqData.contType.SetValue(curLine.substr(14));
		else if (0 == curLine.compare(0, 8, "Status: "))
			status = curLine.substr(8);
		else if (0 == curLine.compare(0, 8, "Location"))
			location = curLine.substr(8);
		else
			reqData.answerHeaders.push_back(curLine);
	}
	if (false == location.empty() && true == status.empty())
	{
		reqData.answerCode = 302;
		reqData.fullFilepath = location;
	}
	else if (false == status.empty())
	{
		if (status.find_first_not_of("0123456789") != 3)
		{
			reqData.closeConnection = true;
			throw 502;
		}
		std::stringstream	tmp(status.substr(0, 3));
		int					code;

		tmp >> code;
		reqData.answerCode = code;
	}
}

std::string Request::GetReqAnswerContentType(const std::string &filepath)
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

void	Request::SendSpecialRequest(const int code)
{
	std::string	body = "<!DOCTYPE html>\n<html>\n<body>\n\n<h1>" + to_string(code) + "</h1>\n\n</body>\n</html>";
	std::string	contentType = "text/html";

	std::map<uint16_t, std::string>::const_iterator	it = getServer().getConfig().error_page.GetValue().find(code);

	if (code >= 100 && code <= 200)
	{
		body.clear();
		contentType = "text/plain";
	}
	else if (it != getServer().getConfig().error_page.GetValue().end())
	{
		std::string	fullpath = getServer().getConfig().root.GetValue();
		fullpath.insert(0, it->second);

		if (0 == access(fullpath.c_str(), F_OK|R_OK))
		{
			body = GetFileData(fullpath);
			contentType = GetReqAnswerContentType(it->second);
		}
	}

	std::string	dataToSend = BuildRequest(body, contentType, code);
	getServer().Send(getClient(), dataToSend);
}

void	Request::AddAdditionalHeaderFlags(std::string &header, const int code, const std::string &body)
{
	for (size_t i = 0; i < _reqData.answerHeaders.size(); ++i)
		header.append(_reqData.answerHeaders[i] + "\r\n");
	if (code == 405)
	{
		header.append("Allow: ");
		for (size_t i = 0; i < GetValidLocation().allow_methods.GetValue().size(); i++)
		{
			header.append(GetValidLocation().allow_methods.GetValue().at(i));
			header.append(i < GetValidLocation().allow_methods.GetValue().size() - 1 ? ", " : "\r\n");
		}
	}
	if (true == _reqData.closeConnection.GetValue())
		header.append("Connection: close\r\n");
	if ((code >= 300 && code < 400) || (code == 201 && true == body.empty()))
		header.append("Location: " + _reqData.fullFilepath + "\r\n");
}
