#include <cstddef>
#include <unistd.h>
#include <vector>

#include "Request.hpp"
#include "Server.hpp"

static std::vector<char *>	VecToTab(const std::vector<std::string> &vec)
{
	std::vector<char *>	tab;

	for (size_t i = 0; i < vec.size(); i++)
		tab.push_back(const_cast<char *>(vec.at(i).c_str()));

	return (tab);
}

static bool	ShouldExecCgi(const std::string s)
{
	if (s.find('.') == std::string::npos)
		return (false);
	if (0 != s.compare(s.find_last_of('.'), 4, ".php"))
		return (false);
	return (true);
}

std::string	Request::ExecCgi(Server *server, const std::string &reqInBody)
{
	if (-1 == access(_reqAnswerParams.first.c_str(), X_OK))
		throw 403;

	std::vector<std::string>	cgiEnvpVec;
	cgiEnvpVec.push_back("REQUEST_METHOD=POST");
	cgiEnvpVec.push_back("SCRIPT_FILENAME=" + _reqAnswerParams.first);
	cgiEnvpVec.push_back("REDIRECT_STATUS=200");
	cgiEnvpVec.push_back("CONTENT_LENGTH=" + _reqContentData.second);
	cgiEnvpVec.push_back("CONTENT_TYPE=" + _reqContentData.first);

	if (false == _reqStartLine.second.empty())
		cgiEnvpVec.push_back("QUERY_STRING=" + _reqStartLine.second);

	std::vector<std::string>	cgiArgsVec;
	cgiArgsVec.push_back("/usr/bin/php-cgi");
	cgiArgsVec.push_back(_reqAnswerParams.first);

	std::vector<char *>	cgiArgsTab = VecToTab(cgiArgsVec);
	std::vector<char *>	cgiEnvpTab = VecToTab(cgiEnvpVec);


	Cgi	cgi(*server);
	cgi.Exec(cgiArgsTab.data(), cgiEnvpTab.data());
	cgi.WriteInput(reqInBody);
	std::string	reqAnswerBody = cgi.ReadOutput();

	return (reqAnswerBody);
}

void	Request::Post(Client *client, Server *server, const std::string &reqInBody)
{
	std::string	reqAnswerBody;

	if (ShouldExecCgi(_reqAnswerParams.first))
		reqAnswerBody = ExecCgi(server, reqInBody);
	else if (true)
		return ;
	else
		throw 405;

	std::string	dataToSend = BuildRequest(reqAnswerBody, "text/plain", _reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
