#include <sstream>
#include <fstream>
#include <sys/stat.h>

#include "Request.hpp"
#include "Exceptions.hpp"
#include "Server.hpp"
#include "utils.hpp"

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

void	Request::BuildErrorRequestBody(const int code)
{
	std::string	body = "<!DOCTYPE html>\n<html>\n<body>\n\n<h1>" + to_string(code) + "</h1>\n\n</body>\n</html>";
	std::string	contentType = "text/html";

	std::map<uint16, std::string>::const_iterator	it = getServer().getConfig().error_page.find(code);

	if (it != getServer().getConfig().error_page.end())
	{
		body = GetFileData(it->second);
		contentType = GetReqContentType(it->second);
	}

	std::string	dataToSend = BuildRequest(body, contentType, code);
	getServer().Send(getClient(), dataToSend);
}

void	Request::AddAdditionalHeaderFlags(std::string &header, const int code)
{
	if (code == 405)
	{
		header.append("Allow: ");
		for (size_t i = 0; i < getvalidLocation().allow_methods.size(); i++)
		{
			header.append(getvalidLocation().allow_methods.at(i));
			header.append(i < getvalidLocation().allow_methods.size() - 1 ? ", " : "\r\n");
		}
	}
	if (code == 413)
		header.append("Connection: close");
}

std::string	Request::GetFileData(const std::string &filepath)
{
	std::ifstream    	file;
	std::stringstream	ss_file;

	file.open(filepath.c_str());
	if (false == file.is_open())
		throw 500;
	ss_file << file.rdbuf();

	return (ss_file.str());
}

std::pair<std::string, int>	Request::GetReqCompleteFilepath(const t_config &serverConf, const t_location &loc, const std::string reqAskedPath)
{
	std::pair<std::string, int> reqParams = std::pair<std::string, int>("", 200);

	if (false == loc.redirection.first.empty())
	{
		reqParams.first = loc.redirection.first;
		reqParams.second = loc.redirection.second;

		return (reqParams);
	}

	std::string	fullpath = (!loc.root.empty() ? loc.root : serverConf.root);
	fullpath.append(reqAskedPath.size() > 0 && reqAskedPath[0] == '/' ? reqAskedPath.substr(1) : reqAskedPath);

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
			// reqParams.first = fullpath; Add later
			std::cout << "AUTOINDEX" << std::endl;
		}
		else
			throw 403;
	}
	else
		throw 403;

	return (reqParams);
}

std::string	Request::GetReqAskedPath(const std::string &reqType, const std::string &input)
{
	std::string	path;
	if (0 != input.compare(0, reqType.length() + 1, reqType + " "))
		throw 400;
	path = input.substr(reqType.length() + 1);
	if (0 != path.compare(path.find(' '), 10, " HTTP/1.1\r"))
		throw 400;
	path.erase(path.find(' '));
	if (path.find('?') != std::string::npos && reqType != "GET")
		path.erase(path.find('?'));
	return (path);
}

std::string Request::GetReqContentType(const std::string &filepath)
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

	if (filepath.find('.') == std::string::npos)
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

std::string	Request::GetContentLength(const std::string &str)
{
	std::string	data;
	std::stringstream	ss(str.substr(16));

	if (ss >> data)
	{
		std::string	tmp;
		ss >> tmp;
		if (tmp != "\0" || false == ss.eof())
			throw ConfigError("Error at end of Content-Length line");
		return (data);
	}
	else
		throw ConfigError("Overflow on Content-Length line");
}

bool	Request::IsBodyTooLarge(const std::string &contLen, Server *server, const t_location &loc)
{
	uint32	bodySize;
	std::stringstream	ss(contLen);

	if (contLen.empty())
		bodySize = 0;
	else if (!(ss >> bodySize))
		return (true);
	if (loc.client_max_body_size.first == true && loc.client_max_body_size.second < bodySize)
		return (false);
	return (server->getConfig().client_max_body_size.second < bodySize);
}

bool	Request::IsValidLocation(const t_location &location, std::string path)
{
	if (0 == path.compare(0, location.path.length(), location.path))
		return (true);
	else if (0 == location.path.compare("~") && std::string::npos != path.find('.'))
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

void	Request::IsMethodAllowed(const t_location &loc, const std::string &method)
{
	if (method != "GET" && method != "POST" && method != "DELETE")
		throw 501;

	for (size_t i = 0; i < loc.allow_methods.size(); i++)
		{
			if (loc.allow_methods.at(i) == method)
				return ;
		}
	throw 405;
}
