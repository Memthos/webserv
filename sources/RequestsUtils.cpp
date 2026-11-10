#include <sstream>
#include <sys/stat.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

std::pair<std::string, std::string>	Request::GetReqStartLine(std::string &input)
{
	std::pair<std::string, std::string>	startLine;

	input.erase(0, input.find(' ') + 1);

	if (input.find(' ') == std::string::npos)
		throw 400;

	startLine.first = input.substr(0, input.find(' '));
	input.erase(0, input.find(' ') + 1);

	if (0 != input.compare(0, 5, "HTTP/"))
		throw 400;
	input.erase(0, 5);
	if (input != "1.1\r" && input != "1.0\r" && input != "0.9\r")
		throw 505;

	if (startLine.first.find('?') != std::string::npos)
	{
		startLine.second = startLine.first.substr(startLine.first.find('?'));
		startLine.first.erase(startLine.first.find('?'));
	}
	return (startLine);
}

std::string	Request::GetContentLength(const std::string &str)
{
	std::string	data;
	std::stringstream	ss(str.substr(16));

	if (ss >> data)
	{
		std::string	tmp;
		ss >> tmp;
		if (tmp != "\0" || false == ss.eof())
			throw 400;
		return (data);
	}
	else
		throw 400;
}

std::pair<std::string, int>	Request::GetReqAnswerParams(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile)
{
	std::pair<std::string, int> reqParams = std::pair<std::string, int>("", 200);

	if (false == loc.redirection.first.empty())
	{
		reqParams.first = loc.redirection.first;
		reqParams.second = loc.redirection.second;

		return (reqParams);
	}

	std::string	fullpath = (!loc.root.empty() ? loc.root : serverConf.root);
	fullpath.append(reqAskedFile.size() > 0 && reqAskedFile[0] == '/' ? reqAskedFile : '/' + reqAskedFile);

	struct stat	st;
	if (stat((fullpath).c_str(), &st) != 0)
	{
		if (errno == EACCES)
			throw 403;
		else if (errno == ENOENT || errno == ENOTDIR)
			throw 404;
		throw 500;
	}
	if (S_ISREG(st.st_mode))
		reqParams.first = fullpath;
	else if (S_ISDIR(st.st_mode))
	{
		if (fullpath[fullpath.size() - 1] != '/')
			fullpath += '/';
		std::string	index = (!loc.index.empty() ? loc.index : serverConf.index);
		if (false == index.empty())
		{
			std::string	indexpath = fullpath + index;
			if (stat(indexpath.c_str(), &st) == 0 && S_ISREG(st.st_mode))
			{
				reqParams.first = indexpath;
				return (reqParams);
			}
		}
		if (true == loc.autoindex)
		{
			reqParams.first = fullpath;
			_isAutoindex = true;
		}
		else
			throw 403;
	}
	else
		throw 403;

	return (reqParams);
}

bool	Request::IsValidLocation(const t_location &location, std::string path)
{
	std::string	locPath = location.path[location.path.length() - 1] == '/' ? location.path.substr(0, location.path.length() - 1) : location.path;

	if (0 == path.compare(0, locPath.length(), locPath))
		return (true);
	else if (0 == locPath.compare("~") && std::string::npos != path.find('.'))
	{
		std::string	ext = path.substr(path.find('.'));
		for (size_t i = 0; i < location.extensions.size(); i++)
		{
			if (0 == ext.compare(location.extensions.at(i)))
				return (true);
		}
	}
	return (false);
}

bool	Request::IsBodyTooLarge(const std::string &contLen, const Server &server)
{
	uint32	bodySize;
	std::stringstream	ss(contLen);

	if (contLen.empty())
		bodySize = 0;
	else if (!(ss >> bodySize))
		return (true);
	if (true == GetValidLocation().client_max_body_size.first)
		return (GetValidLocation().client_max_body_size.second < bodySize);
	return (server.getConfig().client_max_body_size.second < bodySize);
}

bool	Request::IsMethodAllowed(const t_location &loc, const std::string &method)
{
	for (size_t i = 0; i < loc.allow_methods.size(); i++)
		{
			if (loc.allow_methods.at(i) == method)
				return (true);
		}
	return (false);
}

void	Request::ReadLeftData()
{
	ssize_t	bytesToRead;
	std::stringstream	ss(_reqContentData.second);

	if (true == _reqContentData.second.empty() || !(ss >> bytesToRead))
		bytesToRead = -1;

	while (bytesToRead > 0 || (bytesToRead == -1 && getServer().getLastReceivedBytes() >= BUFFER_SIZE))
	{
		_server->Receive(getClient());
		_data.append(getClient().getData());
		getClient().clearData();
		if (bytesToRead != -1)
			bytesToRead -= getServer().getLastReceivedBytes();
	}
}

std::string Request::GetReqAnswerContentType(const std::string &filepath)
{
	const std::pair<std::string, std::string>	extensions[] = {
		std::pair<std::string, std::string>(".png", "image/png"),
		std::pair<std::string, std::string>(".jpg", "image/jpg"),
		std::pair<std::string, std::string>(".ico", "image/ico"),
		std::pair<std::string, std::string>(".css", "text/css"),
		std::pair<std::string, std::string>(".js", "text/javascript"),
		std::pair<std::string, std::string>(".woff", "text/woff"),
		std::pair<std::string, std::string>(".woff2", "text/woff2"),
		std::pair<std::string, std::string>(".html", "text/html")};

	if (_isAutoindex)
		return ("text/html");
	else if (filepath.find('.') == std::string::npos)
		return ("text/plain");
	std::string	ext = filepath.substr(filepath.find_last_of('.'));

	for (size_t i = 0; i < sizeof(extensions) / sizeof(extensions[0]); i++)
	{
		if (extensions[i].first == ext)
			return (extensions[i].second);
	}
	std::cout << "NEW EXT: " << ext << std::endl;
	return ("text/plain");
}

void	Request::BuildErrorRequestBody(const int code)
{
	std::string	body = "<!DOCTYPE html>\n<html>\n<body>\n\n<h1>" + to_string(code) + "</h1>\n\n</body>\n</html>";
	std::string	contentType = "text/html";

	std::map<uint16, std::string>::const_iterator	it = getServer().getConfig().error_page.find(code);

	if (it != getServer().getConfig().error_page.end())
	{
		body = GetFileData(!GetValidLocation().root.empty() ? GetValidLocation().root : getServer().getConfig().root + it->second);
		contentType = GetReqAnswerContentType(it->second);
	}

	std::string	dataToSend = BuildRequest(body, contentType, code);
	getServer().Send(getClient(), dataToSend);
}

void	Request::AddAdditionalHeaderFlags(std::string &header, const int code)
{
	if (code == 405)
	{
		header.append("Allow: ");
		for (size_t i = 0; i < GetValidLocation().allow_methods.size(); i++)
		{
			header.append(GetValidLocation().allow_methods.at(i));
			header.append(i < GetValidLocation().allow_methods.size() - 1 ? ", " : "\r\n");
		}
	}
	if (true == _closeConnection || code == 413)
		header.append("Connection: close\r\n");
	if (code >= 300 && code < 400)
		header.append("Location: " + _reqAnswerParams.first + "\r\n");
}
