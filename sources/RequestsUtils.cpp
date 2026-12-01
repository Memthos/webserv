#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

void	Request::GetReqStartLine(std::string &input)
{
	input.erase(0, input.find(' ') + 1);

	if (input.find(' ') == std::string::npos)
	{
		_reqData.closeConnection = true;
		throw 400;
	}

	_reqData.wantedFile = input.substr(0, input.find(' '));
	if (_reqData.wantedFile.length() > 8192)
	{
		_reqData.closeConnection = true;
		throw 414;
	}
	if(_reqData.wantedFile[0] != '/' || _reqData.wantedFile.find_first_of(std::string(" \t\r\n\0", 5)) != std::string::npos)
	{
		if (0 != _reqData.wantedFile.compare(0, 7, "http://"))
		{
			_reqData.closeConnection = true;
			throw 400;
		}
		_reqData.wantedFile.erase(0, 7);
		if (iptos(getServer().getAddress()) == "127.0.0.1" || iptos(getServer().getAddress()) == "localhost" || iptos(getServer().getAddress()) == "0.0.0.0")
		{
			if (0 != _reqData.wantedFile.compare(0, 9, "127.0.0.1") && 0 != _reqData.wantedFile.compare(0, 9, "localhost") && 0 != _reqData.wantedFile.compare(0, 7, "0.0.0.0"))
			{
				_reqData.closeConnection = true;
				throw 400;
			}
		}
		else if (0 != _reqData.wantedFile.compare(0, to_string(getServer().getAddress()).length(), to_string(getServer().getAddress())))
		{
			_reqData.closeConnection = true;
			throw 400;
		}
		_reqData.wantedFile.erase(0, _reqData.wantedFile.find(':'));
		if (true == _reqData.wantedFile.empty())
		{
			_reqData.closeConnection = true;
			throw 400;
		}
		if (0 != _reqData.wantedFile.compare(0, 1 + to_string(getServer().getPort()).length(), ":" + to_string(getServer().getPort())))
		{
			_reqData.closeConnection = true;
			throw 400;
		}
		_reqData.wantedFile.erase(0, 1 + to_string(getServer().getPort()).length());

		if (_reqData.wantedFile[0] != '/')
		{
			_reqData.closeConnection = true;
			throw 400;
		}
	}
	input.erase(0, input.find(' ') + 1);

	if (0 != input.compare(0, 5, "HTTP/"))
	{
		_reqData.closeConnection = true;
		throw 400;
	}
	input.erase(0, 5);
	if (input != "1.1" && input != "1.0" && input != "0.9")
	{
		_reqData.closeConnection = true;
		throw 505;
	}

	if (_reqData.wantedFile.find('?') != std::string::npos)
	{
		_reqData.query = _reqData.wantedFile.substr(_reqData.wantedFile.find('?') + 1);
		_reqData.wantedFile.erase(_reqData.wantedFile.find('?'));
	}
}

void	Request::GetContentLength(const std::string &str)
{
	std::stringstream	ss(str);
	std::string			data;

	if (str.find_first_not_of("0123456789") != std::string::npos)
	{
		_reqData.closeConnection = true;
		throw 400;
	}

	if (!(ss >> data))
	{
		_reqData.closeConnection = true;
		throw 400;
	}
	size_t	value;
	std::stringstream	tmp(data);

	if (true == data.empty() || !(tmp >> value))
	{
		_reqData.closeConnection = true;
		throw 400;
	}
	_reqData.contentLength.SetValue(data);
}

bool	Request::ShouldExecCGI(const std::string &path, const t_location &loc)
{
	if (false == loc.cgi_pass.GetIsSet())
		return (false);

	struct stat	st;
	if (stat((path).c_str(), &st) != 0 || true == S_ISDIR(st.st_mode))
		return (false);

	std::string	filename =  path.substr(path.find_last_of('/') + 1);
	size_t	extPos = filename.find_last_of('.');

	if (extPos == std::string::npos || 0 != filename.compare(extPos, std::string::npos, ".php"))
		return (false);

	if (-1 == access(path.c_str(), R_OK))
		return (false);

	_reqData.execCGI = true;
	return (true);
}

void	Request::GetReqCompletePath(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile)
{
	if (true == loc.redirection.GetIsSet())
	{
		_reqData.fullFilepath = loc.redirection.GetValue().second;

		throw loc.redirection.GetValue().first;
	}

	std::string	fullpath = loc.root.GetIsSet() ? loc.root.GetValue() : serverConf.root.GetValue();
	fullpath.append(reqAskedFile);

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
	{
		bool	canExecCGI = (getType() == "GET" || getType() == "POST") && ShouldExecCGI(fullpath, loc);
		if (getType() != "POST" || canExecCGI)
			_reqData.fullFilepath = fullpath;
		else
			throw 403;
	}
	else if (S_ISDIR(st.st_mode))
	{
		if (fullpath[fullpath.length() - 1] != '/')
		{
			_reqData.fullFilepath = reqAskedFile + '/';
			if (false == _reqData.query.empty())
				_reqData.fullFilepath += '?' + _reqData.query;

			throw 301;
		}
		std::string	index = loc.index.GetIsSet() ? loc.index.GetValue() : serverConf.index.GetValue();
		if (false == index.empty())
		{
			std::string	indexpath = fullpath + index;
			if (stat(indexpath.c_str(), &st) == 0 && S_ISREG(st.st_mode))
			{
				bool	canExecCGI = (getType() == "GET" || getType() == "POST") && ShouldExecCGI(indexpath, loc);
				if (getType() == "GET" || canExecCGI)
				{
					_reqData.fullFilepath = indexpath;
					return ;
				}
			}
		}
		if (getType() == "GET" && true == loc.autoindex.GetValue())
		{
			_reqData.fullFilepath = fullpath;
			_reqData.autoindex = true;
		}
		else if (getType() == "POST" && true == loc.sendfile.GetValue())
			_reqData.fullFilepath = fullpath;
		else
			throw 403;
	}
	else
		throw 403;
}

void	Request::CheckRealPath(const std::string &str)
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

bool	Request::IsValidLocation(const t_location &location, std::string path)
{
	std::string	locPath = location.path.GetValue();

	if (locPath[locPath.length() - 1] == '/')
		locPath.erase(locPath.length() - 1);

	if (0 != locPath.compare("~") && 0 == path.compare(0, locPath.length(), locPath) && (path[locPath.length()] == '/' || path[locPath.length()] == '\0'))
	{
		if (_validLocation != NULL)
		{
			if (0 == _validLocation->path.GetValue().compare("~"))
				return (false);

			else if (_validLocation->path.GetValue() > location.path.GetValue())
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

bool	Request::IsMethodAllowed(const t_location &loc, const std::string &method)
{
	for (size_t i = 0; i < loc.allow_methods.GetValue().size(); i++)
		{
			if (loc.allow_methods.GetValue().at(i) == method)
				return (true);
		}
	return (false);
}

bool	Request::IsBodyTooLarge(const std::string &contentLength, const Server &server)
{
	uint32	bodySize;
	std::stringstream	ss(contentLength);

	if (contentLength.empty())
		bodySize = 0;
	else if (!(ss >> bodySize))
		return (true);

	if (true == GetValidLocation().client_max_body_size.GetIsSet())
		return (GetValidLocation().client_max_body_size.GetValue() < bodySize);

	return (server.getConfig().client_max_body_size.GetValue() < bodySize);
}

size_t	Request::GetTransferEncodingBodySize()
{
	size_t	size = 0;
	time_t	timeout = time(NULL) + 3;
	uint32	maxSize = GetValidLocation().client_max_body_size.GetIsSet() ? GetValidLocation().client_max_body_size.GetValue() : getServer().getConfig().client_max_body_size.GetValue();

	while (getData().find('\n') == std::string::npos)
	{
		if (time(NULL) > timeout)
		{
			_reqData.closeConnection = true;
			throw 408;
		}
		_server->Receive(getClient());
		_data.append(getClient().getData());
		getClient().clearData();
	}

	std::string	hexaLine = getData().substr(0, getData().find('\n'));
	_data.erase(0, getData().find('\n') + 1);

	if (hexaLine.find_first_of("0123456789ABCDEFabcdef") != 0)
	{
		_reqData.closeConnection = true;
		throw 400;
	}

	size_t	digit = 1;
	for (size_t i = 0; i < hexaLine.length(); ++i)
	{
		if (hexaLine[i] >= '0' && hexaLine[i] <= '9')
			digit = (hexaLine[i] - '0');
		else if (hexaLine[i] >= 'A' && hexaLine[i] <= 'F')
			digit = (hexaLine[i] - 'A' + 10);
		else if (hexaLine[i] >= 'a' && hexaLine[i] <= 'f')
			digit = (hexaLine[i] - 'a' + 10);
		else if (hexaLine[i] == ';' || hexaLine[i] == '\r')
			break ;
		else
			throw 400;

		size = size * 16 + digit;

		if (maxSize < size)
		{
			_reqData.closeConnection = true;
			throw 413;
		}
	}
	return (size);
}

static bool	FinishedReceiveTrailers(const std::string &str, t_reqData &reqData)
{
	std::stringstream	ss(str);
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (curLine.find('\r') == std::string::npos || curLine.find(':') == 0)
		{
			reqData.closeConnection = true;
			throw 400;
		}
		if (curLine == "\r")
			return (true);
	}
	return (false);
}

void	Request::RemoveTransferEncodingTrailers()
{
	time_t	timeout = time(NULL) + 3;

	while (false == FinishedReceiveTrailers(getData(), _reqData))
	{
		if (time(NULL) > timeout)
		{
			_reqData.closeConnection = true;
			throw 408;
		}
		_server->Receive(getClient());
		_data.append(getClient().getData());
		getClient().clearData();
	}

	std::stringstream	ss(getData());
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("\r"))
			break ;

		if (curLine.find(':') != std::string::npos)
			_data.erase(getData().find(curLine), curLine.length() + 1);
	}
}

void	Request::CheckCRLF()
{
	RemoveTransferEncodingTrailers();
	ReadNBytes(2);
	if (0 != getData().compare(0, 2, "\r\n"))
	{
		_reqData.closeConnection = true;
		throw 400;
	}

	_data.erase(0, getData().find('\n') + 1);
}

std::string	Request::ReadTransferEncodingBodies()
{
	uint32	maxSize = GetValidLocation().client_max_body_size.GetIsSet() ? GetValidLocation().client_max_body_size.GetValue() : getServer().getConfig().client_max_body_size.GetValue();
	size_t		totalBodiesSize = 0;
	size_t		curBodySize = 0;
	std::string	data;

	while (true)
	{
		curBodySize = GetTransferEncodingBodySize();
		if (curBodySize == 0)
		{
			CheckCRLF();
			break ;
		}

		totalBodiesSize += curBodySize;

		if (maxSize < totalBodiesSize)
		{
			_reqData.closeConnection = true;
			throw 413;
		}

		ReadNBytes(curBodySize);

		data.append(getData().substr(0, curBodySize));
		_data.erase(0, curBodySize);

		CheckCRLF();
	}

	if (false == getData().empty())
		getClient().addData(getData());
	return (data);
}

void	Request::ReadNBytes(const size_t wantedBodyBytes)
{
	time_t		timeout = time(NULL) + 3;

	while (getData().length() < wantedBodyBytes)
	{
		if (time(NULL) > timeout)
		{
			_reqData.closeConnection = true;
			throw 408;
		}
		_server->Receive(getClient());
		_data.append(getClient().getData());
		getClient().clearData();
	}
}

std::string	Request::ReadLeftData()
{
	size_t		bodySize = 0;
	std::string	data;

	if (true == _reqData.expect.GetIsSet())
	{
		std::stringstream	ss(_reqData.expect.GetValue());
		int					code;

		ss >> code;
		SendSpecialRequest(code);
	}

	if (true == _reqData.transferEncoding.GetValue())
	{
		data = ReadTransferEncodingBodies();
		return (data);
	}

	std::stringstream	ss(_reqData.contentLength.GetValue());
	ss >> bodySize;

	if (_reqData._reqSize - _reqData._reqHeaderSize == bodySize)
		return (getData());

	else if (_reqData._reqSize - _reqData._reqHeaderSize > bodySize)
	{
		data = getData().substr(0, bodySize);

		getClient().addData(getData().substr(bodySize));
		return (data);
	}

	ReadNBytes(bodySize);
	data = getData().substr(0, bodySize);

	if (getData().length() > bodySize)
		getClient().addData(getData().substr(bodySize + 1));
	return (data);
}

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

	if (_reqData.autoindex)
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

	std::map<uint16, std::string>::const_iterator	it = getServer().getConfig().error_page.GetValue().find(code);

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
