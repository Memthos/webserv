#include <string>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

std::pair<std::string, std::string>	Request::ParseHeaderLine(const std::string &line, const std::string &requestType)
{
	std::pair<std::string, std::string>	element;

	if (0 == line.compare(0, requestType.length() + 1, requestType + " "))
	{
		element.first = line.substr(0, line.find(" "));
		element.second = line.substr(line.find(" ") + 1);
	}
	else
	{
		element.first = line.substr(0, line.find(": "));
		element.second = line.substr(line.find(": ") + 2);
	}

	return (element);
}

static bool	FormateLine(std::stringstream &ss, std::string &line, const std::string &requestType)
{
	if (!std::getline(ss, line))
		return (false);

	if (0 == line.compare("\r"))
		return (true);

	if (line[line.length() - 1] != '\r')
		return (false);
	line.erase(line.length() - 1);

	if (0 == line.compare(0, requestType.length() + 1, requestType + " "))
		return (true);

	if (line.find(": ") == std::string::npos || line.find(": ") + 2 > line.length())
		return (false);

	if (line.find(" ") < line.find(":"))
		return (false);

	return (true);
}

void	Request::GetRequestHeaders()
{
	std::stringstream	ss(getData());
	std::string			curLine;

	_requestInFullSize = getData().length();

	while (FormateLine(ss, curLine, getType()))
	{
		if (0 == curLine.compare(0, getType().length() + 1, getType() + " ") && curLine.length() + 1 > 8192)
		{
			_closeConnection = true;
			throw 414;
		}

		_requestInHeadersSize += curLine.length() + 1;
		if (_requestInHeadersSize > 32768)
		{
			_closeConnection = true;
			throw 431;
		}

		_pendingData.erase(0, _pendingData.find('\n') + 1);

		if (0 == curLine.compare("\r"))
			return ;

		if (_requestInHeaders.insert(ParseHeaderLine(curLine, getType())).second == false)
			break ;
	}
	_closeConnection = true;
	throw 400;
}

static bool	IsRequestInFileValid(std::string &input, const std::string &host, const std::string &listen)
{
	if (input.find_first_of(std::string(" \t\r\n\0", 5)) != std::string::npos)
		return (false);

	if (input[0] == '/')
		return (true);
	else if (0 != input.compare(0, 7, "http://") || input.find(':', 8) == std::string::npos)
		return (false);

	if (0 == input.compare(7, host.length(), host) || 0 == host.compare("0.0.0.0")
			|| ((0 == host.compare("127.0.0.1") || 0 == host.compare("localhost"))
			&& (0 == input.compare(7, 9, "127.0.0.1") || 0 == input.compare(7, 9, "localhost"))))
		input.erase(0, input.find(':', 7) + 1);
	else
		return (false);

	if (true == input.empty())
		return (false);

	if (0 != input.compare(0, listen.length(), listen) || input[listen.length()] != '/')
		return (false);

	input.erase(0, listen.length());

	return (true);
}

void	Request::ParseRequestStartLine(const std::string &input)
{
	std::string	data(input);

	if (data.find(' ') == std::string::npos)
	{
		_closeConnection = true;
		throw 400;
	}
	_requestInFile = data.substr(0, data.find(' '));
	if (false == IsRequestInFileValid(_requestInFile, iptos(getServer().getAddress()), to_string(getServer().getPort())))
	{
		_closeConnection = true;
		throw 400;
	}

	if (_requestInFile.find('?') != std::string::npos)
	{
		_requestInQuery = _requestInFile.substr(_requestInFile.find('?') + 1);
		_requestInFile.erase(_requestInFile.find('?'));
	}

	data.erase(0, data.find(' ') + 1);

	if (0 != data.compare(0, 5, "HTTP/") || data.length() != 8)
	{
		_closeConnection = true;
		throw 400;
	}

	if (0 != data.compare(5, 3, "0.9") && 0 != data.compare(5, 3, "1.1") && 0 != data.compare(5, 3, "1.1"))
	{
		_closeConnection = true;
		throw 505;
	}
}

static bool IsHostHeaderValid(const std::string &input)
{
	std::string	data(input);

	if (false == std::isalnum(data[6]) && data[6] != '-' && data[6] != '_')
		return (false);
	data.erase(0, data.find(':', 6));

	if (true == data.empty())
		return (false);

	if (data.find_first_of("0123456789") != 1)
		return (false);
	return (true);
}

void	Request::CheckHostHeader(const std::string &input, const std::string &host, const std::string &listen)
{
	std::string	data(input);

	if (true == data.empty() || false == IsHostHeaderValid(data))
	{
		_closeConnection = true;
		throw 400;
	}

	if (0 == data.compare(7, host.length(), host) || 0 == host.compare("0.0.0.0")
			|| ((0 == host.compare("127.0.0.1") || 0 == host.compare("localhost"))
			&& (0 == data.compare(0, 9, "127.0.0.1") || 0 == data.compare(0, 9, "localhost"))))
		data.erase(0, data.find(':') + 1);
	else
	{
		_closeConnection = true;
		throw 421;
	}

	if (0 != data.compare(listen))
	{
		_closeConnection = true;
		throw 421;
	}
}

void	Request::ParseContentLength(const std::string &input)
{
	if (true == input.empty())
	{
		_requestInContentLength = 0;
		return ;
	}

	if(input.find_first_not_of("0123456789") != std::string::npos)
	{
		_closeConnection = true;
		throw 400;
	}

	std::stringstream	ss(input);
	if (!(ss >> _requestInContentLength))
	{
		_closeConnection = true;
		throw 400;
	}
}

void	Request::ParseConnection(const std::string &input)
{
	if (true == input.empty())
		return ;

	if (0 == input.compare("close"))
		_closeConnection = true;
	else if (0 != input.compare("keep-alive"))
	{
		_closeConnection = true;
		throw 400;
	}
}

void	Request::ParseTransferEncoding(const std::string &input)
{
	if (true == input.empty())
		return ;

	if (0 == input.compare("chunked"))
	{
		_chunkedRequest = true;
		return ;
	}

	_closeConnection = true;
	if (0 != input.compare("compress") && 0 != input.compare("deflate") && 0 != input.compare("gzip"))
		throw 400;
	throw 501;
}

void	Request::ParseExpect(const std::string &input)
{
	if (true == input.empty())
		return ;

	if (0 != input.compare("100-continue"))
	{
		_closeConnection = true;
		throw 400;
	}
	_expect = true;
}

bool	Request::IsValidLocation(const t_location &location, std::string path)
{
	std::string	locPath = location.path.GetValue();

	if (locPath[locPath.length() - 1] == '/')
		locPath.erase(locPath.length() - 1);

	if (0 != locPath.compare("~") && 0 == path.compare(0, locPath.length(), locPath) && (path[locPath.length()] == '/' || path[locPath.length()] == '\0'))
	{
		if (_validRequestLocation != NULL)
		{
			if (0 == GetValidLocation().path.GetValue().compare("~"))
				return (false);

			else if (GetValidLocation().path.GetValue() > location.path.GetValue())
				return (false);
		}
		return (true);
	}
	else if (0 == locPath.compare("~") && std::string::npos != path.find('.'))
	{
		std::string	ext = path.substr(path.find('.'));
		for (size_t i = 0; i < location.extensions.GetValue().size(); i++)
		{
			if (0 == ext.compare(location.extensions.GetValue().at(i)))
				return (true);
		}
	}
	return (false);
}

void	Request::GetValidMethod()
{
	size_t	index = 0;

	for (; index < getServer().getConfig().locations.size(); ++index)
	{
		if (IsValidLocation(getServer().getConfig().locations.at(index), _requestInFile))
			_validRequestLocation = &getServer().getConfig().locations.at(index);
	}

	if (NULL == _validRequestLocation)
	{
		_closeConnection = true;
		throw 404;
	}

	for (size_t i = 0; i < GetValidLocation().allow_methods.GetValue().size(); ++i)
	{
		if (GetValidLocation().allow_methods.GetValue()[i] == getType())
			return ;
	}
	_closeConnection = true;
	throw 405;
}

void	Request::CheckAbilityToReadRequestBody()
{
	if (false == GetHeaderValue(_requestInHeaders, "Content-Length").empty() && true == _chunkedRequest)
	{
		_closeConnection = true;
		throw 400;
	}
	else if (0 == getType().compare("POST") && true == GetHeaderValue(_requestInHeaders, "Content-Length").empty() && false == _chunkedRequest)
	{
		_closeConnection = true;
		throw 411;
	}

	if (false == GetHeaderValue(_requestInHeaders, "Content-Length").empty() && true == IsBodyTooLarge(_requestInContentLength))
	{
		_closeConnection = true;
		throw 413;
	}
}

bool	Request::IsBodyTooLarge(const size_t size)
{
	if (true == GetValidLocation().client_max_body_size.GetIsSet())
		return (GetValidLocation().client_max_body_size.GetValue() < size);

	return (getServer().getConfig().client_max_body_size.GetValue() < size);
}

static bool	CheckHiddenFile(const std::string &str)
{
	std::string	filename = str.substr(str.find_last_of('/') + 1);

	if (filename[0] == '.')
		return (true);
	return (false);
}

static void	GetPathType(const std::string path, struct stat *st)
{
	if (stat((path).c_str(), st) != 0)
	{
		if (errno == EACCES)
			throw 403;
		else if (errno == ENOENT || errno == ENOTDIR)
			throw 404;
		throw 500;
	}
}

bool	Request::ShouldExecCGI(const std::string &path, const t_location &loc)
{
	if (false == loc.cgi_pass.GetIsSet())
		return (false);

	if (0 != getType().compare("GET") && 0 != getType().compare("POST"))
		return (false);

	struct stat	st;
	if (stat((path).c_str(), &st) != 0 || true == S_ISDIR(st.st_mode))
		return (false);

	std::string	ext =  path.substr(path.find_last_of('/') + 1);
	ext.erase(0, ext.find_last_of('.') + 1);

	if (true == ext.empty() || 0 != ext.compare("php"))
		return (false);

	if (-1 == access(path.c_str(), R_OK))
		return (false);

	_cgi = true;

	return (true);
}

bool	Request::CanExecMultipart()
{
	if (0 != getType().compare("POST") || false == GetValidLocation().sendfile.GetValue())
		return (false);


	_boundary = GetHeaderValue(_requestInHeaders, "Content-Type");
	if (true == _boundary.empty() || 0 != _boundary.compare(0, 19, "multipart/form-data"))
		return (false);
	_boundary.erase(0, 19);

	if (true == _boundary.empty() || _boundary[0] != ';')
		throw 400;
	_boundary.erase(0, 1);

	RemoveBlankSpaces(_boundary);

	if (true == _boundary.empty() || 0 != _boundary.compare(0, 9, "boundary=") || _boundary.length() < 10)
		throw 400;
	_boundary.erase(0, 9);

	if (_boundary[0] == '\"')
	{
		if (_boundary[_boundary.length() - 1] != '\"')
			throw 400;

		_boundary.erase(0, 1);
		_boundary.erase(_boundary.length() - 1, 1);
	}
	return (true);
}

void	Request::GetRequestInFileRealPathDirectoryParsing(const std::string dirPath)
{
	if (dirPath[dirPath.length() - 1] != '/')
	{
		_requestInFileRealPath = _requestInFile + "/";
		if (false == _requestInQuery.empty())
			_requestInFileRealPath.append("?" + _requestInQuery);

		throw 301;
	}

	std::string	indexFilename = GetValidLocation().index.GetIsSet() ? GetValidLocation().index.GetValue() : getServer().getConfig().index.GetValue();
	if (false == indexFilename.empty())
	{
		std::string	indexPath = dirPath + indexFilename;

		struct stat	st;
		if (stat(indexPath.c_str(), &st) == 0 && S_ISREG(st.st_mode))
		{
			bool	execCGI = ShouldExecCGI(indexPath, GetValidLocation());
			if (0 == getType().compare("GET") || true == execCGI)
			{
				_requestInFileRealPath = indexPath;
				return ;
			}
		}
	}
	if (0 == getType().compare("GET") && true == GetValidLocation().autoindex.GetValue())
	{
		_requestInFileRealPath = dirPath;
		_autoindex = true;
	}
	else if (true == CanExecMultipart())
	{
		_requestInFileRealPath = dirPath;
		_sendfile = true;
	}
	else
		throw 403;
}

void	Request::GetRequestInFileRealPath()
{
	std::string	fullpath = GetValidLocation().root.GetIsSet() ? GetValidLocation().root.GetValue() : getServer().getConfig().root.GetValue();
	fullpath.append(_requestInFile);

	if (true == GetValidLocation().redirection.GetIsSet())
	{
		_requestInFileRealPath = fullpath + GetValidLocation().redirection.GetValue().second;
		throw GetValidLocation().redirection.GetValue().first;
	}

	struct stat	st;
	GetPathType(fullpath, &st);
	if (S_ISREG(st.st_mode))
	{
		bool	execCGI = ShouldExecCGI(fullpath, GetValidLocation());
		if (0 != getType().compare("POST") || true == execCGI)
			_requestInFileRealPath = fullpath;
		else
			throw 403;
	}
	else if (S_ISDIR(st.st_mode))
		GetRequestInFileRealPathDirectoryParsing(fullpath);
	else
		throw 403;
}

void	Request::CheckCleanRealPath(std::string &path)
{
	while (path.find("//") != std::string::npos)
		path.erase(path.find("//", 1));

	std::vector<std::string>	splittedPath = split(path, '/');
	std::vector<std::string>	curPath;

	for (size_t i = 0; i < splittedPath.size(); ++i)
	{
		if (true == splittedPath[i].empty() || 0 == splittedPath[i].compare("."))
			continue ;
		else if (0 == splittedPath[i].compare(".."))
		{
			if (true == curPath.empty())
				throw 403;
			curPath.pop_back();
		}
		else
			curPath.push_back(splittedPath[i]);
	}
}

void	Request::ParseRequest()
{
	GetRequestHeaders();

	ParseRequestStartLine(GetHeaderValue(_requestInHeaders, getType()));
	_requestInHeaders.erase(getType());

	CheckHostHeader(GetHeaderValue(_requestInHeaders, "Host"), iptos(getServer().getAddress()), to_string(getServer().getPort()));

	ParseContentLength(GetHeaderValue(_requestInHeaders, "Content-Length"));
	ParseConnection(GetHeaderValue(_requestInHeaders, "Connection"));
	ParseTransferEncoding(GetHeaderValue(_requestInHeaders, "Transfer-Encoding"));
	ParseExpect(GetHeaderValue(_requestInHeaders, "Expect"));

	GetValidMethod();

	CheckAbilityToReadRequestBody();

	if (CheckHiddenFile(_requestInFile))
		throw 404;

	GetRequestInFileRealPath();
	CheckCleanRealPath(_requestInFileRealPath);
}
