#include <vector>
#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

static std::vector<char *>	VecToTab(const std::vector<std::string> &vec)
{
	std::vector<char *>	tab;

	for (size_t i = 0; i < vec.size(); i++)
		tab.push_back(const_cast<char *>(vec.at(i).c_str()));

	return (tab);
}

static std::string	CreateHTTPHeader(const std::string &type, const std::string &value)
{
	std::string	data = "HTTP_" + type + "=" + value;

	for (size_t i = 5; i < data.length() && data[i] != '='; ++i)
	{
		if (data[i] == '-')
			data[i] = '_';
		else if (std::isalpha(data[i]))
			data[i] = std::toupper(data[i]);
	}
	return (data);
}

void	Request::CreateCGI(Server *server)
{
	if (-1 == access(_requestInFileRealPath.c_str(), X_OK))
		throw 403;

	std::vector<std::string>	cgiEnvpVec;
	cgiEnvpVec.push_back("REQUEST_METHOD=" + getType());
	cgiEnvpVec.push_back("QUERY_STRING=" + _requestInQuery);
	cgiEnvpVec.push_back("SCRIPT_NAME=" + _requestInFile);
	cgiEnvpVec.push_back("SCRIPT_FILENAME=" + _requestInFileRealPath);
	std::string	requestUri = _requestInFile;
	if (false == _requestInQuery.empty())
		requestUri.append("?" + _requestInQuery);
	cgiEnvpVec.push_back("REQUEST_URI=" +requestUri);
	cgiEnvpVec.push_back("SERVER_NAME=" + iptos(getServer().getConfig().host.GetValue()));
	cgiEnvpVec.push_back("SERVER_PORT=" + to_string(getServer().getConfig().listen.GetValue()));
	cgiEnvpVec.push_back("SERVER_PROTOCOL=HTTP/1.1");
	cgiEnvpVec.push_back("SERVER_SOFTWARE=webserv/1.0");
	cgiEnvpVec.push_back("GATEWAY_INTERFACE=CGI/1.1");
	cgiEnvpVec.push_back("REMOTE_ADDR=" + iptos(getClient().getAddress()));

	cgiEnvpVec.push_back("CONTENT_LENGTH=" +  to_string(_requestInBody.length()));
	cgiEnvpVec.push_back("CONTENT_TYPE=" + GetHeaderValue(_requestInHeaders, "Content-Type"));

	cgiEnvpVec.push_back("REDIRECT_STATUS=200");

	std::map<std::string, std::string>::const_iterator	it;
	for (it = _requestInHeaders.begin(); it != _requestInHeaders.end(); ++it)
		cgiEnvpVec.push_back(CreateHTTPHeader(it->first, it->second));


	std::vector<std::string>	cgiArgsVec;
	cgiArgsVec.push_back(GetValidLocation().cgi_pass.GetValue());
	cgiArgsVec.push_back(_requestInFileRealPath);

	std::vector<char *>	cgiArgsTab = VecToTab(cgiArgsVec);
	cgiArgsTab.push_back(NULL);

	std::vector<char *>	cgiEnvpTab = VecToTab(cgiEnvpVec);
	cgiEnvpTab.push_back(NULL);

	_requestCgiPid = server->addCGI(20, cgiArgsTab.data(), cgiEnvpTab.data());
	_cgi = true;
}
