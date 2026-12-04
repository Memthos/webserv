#include "Request.hpp"
#include "Client.hpp"
#include "Server.hpp"

Request::Request() {
	_requestFn = NULL;
	_validRequestLocation = NULL;
	_closeConnection = false;
	_chunkedRequest = false;
	_expect = false;
	_autoindex = false;
	_cgi = false;
	_requestCgiPid = -1;
	_sendfile = false;
	_requestInFullSize = 0;
	_requestInHeadersSize = 0;
	_requestInContentLength = 0;
	_requestAnswerCode = 200;
}

Request::Request(Client &client, Server &server)
{
	_client = &client;
	_pendingData = client.getData();
	_server = &server;
	_type = getData().substr(0, getData().find_first_of(' '));
	_requestFn = getRequestFnptr(_type);
	_validRequestLocation = NULL;
	_requestOutContentType = "text/plain";
	_closeConnection = false;
	_chunkedRequest = false;
	_expect = false;
	_autoindex = false;
	_cgi = false;
	_requestCgiPid = -1;
	_sendfile = false;
	_requestInFullSize = 0;
	_requestInHeadersSize = 0;
	_requestInContentLength = 0;
	_requestAnswerCode = 200;
	return ;
}

Request::Request(const Request &other)
{
	*this = other;
	return ;
}

Request &Request::operator=(const Request &other)
{
	if (this != &other)
	{
		_server = &other.getServer();
		_client = &other.getClient();
		_pendingData = other.getData();
		_type = other.getType();
		_requestFn = other.getRequestFn();
		_validRequestLocation = other._validRequestLocation;
		_requestInBody = other._requestInBody;
		_requestOutBody = other._requestOutBody;
		_requestOutContentType = other._requestOutContentType;
		_requestOutSpecialHeaders = other._requestOutSpecialHeaders;
		_closeConnection = other._closeConnection;
		_chunkedRequest = other._chunkedRequest;
		_expect = other._expect;
		_autoindex = other._autoindex;
		_cgi = other._cgi;
		_requestCgiPid = other._requestCgiPid;
		_sendfile = other._sendfile;
		_boundary = other._boundary;
		_requestInFullSize = other._requestInFullSize;
		_requestInHeadersSize = other._requestInHeadersSize;
		_requestInHeaders = other._requestInHeaders;
		_requestInFile = other._requestInFile;
		_requestInQuery = other._requestInQuery;
		_requestInContentLength = other._requestInContentLength;
		_requestInFileRealPath = other._requestInFileRealPath;
		_requestAnswerCode = other._requestAnswerCode;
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
	return (_pendingData);
}

const std::string	&Request::getType() const
{
	return (_type);
}

bool	Request::GetCreatedCgi() const
{
	return (_cgi);
}

void	Request::SetCreatedCgi(const bool value)
{
	_cgi = value;
}

pid_t				Request::GetCgiPid() const
{
	return (_requestCgiPid);
}

const std::string	&Request::GetRequestInBody() const
{
	return (_requestInBody);
}

void	Request::SetRequestOutBody(const std::string &data)
{
	_requestOutBody = data;
}

const requestFnptr	&Request::getRequestFn() const
{
	return (_requestFn);
}

const t_location	&Request::GetValidLocation() const
{
	return (*_validRequestLocation);
}

void	Request::clearData()
{
	_pendingData.clear();
	return ;
}

void	Request::SetCloseConnection(const bool value)
{
	_closeConnection = value;
}

requestFnptr	Request::getRequestFnptr(const std::string &name)
{
	size_t index;
	const std::pair<std::string, requestFnptr>	requests[] = {
		std::pair<std::string, requestFnptr>("GET", &Request::RequestGET),
		std::pair<std::string, requestFnptr>("POST", &Request::RequestPOST),
		std::pair<std::string, requestFnptr>("DELETE", &Request::RequestDELETE)};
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

void	Request::exec()
{
	if (NULL == _requestFn)
	{
		_closeConnection = true;
		SendRequest(501);
		getClient().setStatus((CLIENT_DISCONNECTED));
		return ;
	}
	try
	{
		ParseRequest();
		(this->*_requestFn)();

		if (false == _cgi)
		{
			_requestOutContentType = GetFileType(_requestInFileRealPath);
			SendRequest(_requestAnswerCode, _requestOutBody);
		}
	}
	catch (const int code)
	{
		SendRequest(code);
		_cgi = false;
		if (true == _expect)
			_closeConnection = true;
		if (false == _closeConnection)
		{
			try
			{
				GetRequestBody();
			}
			catch (const int code)
			{
				_closeConnection = true;
			}
		}
	}
	if (true == _closeConnection)
		getClient().setStatus((CLIENT_DISCONNECTED));
}
