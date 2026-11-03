#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"

char	**VecToCharTab(const std::vector<std::string> &vec)
{
	char	**tab = new char*[vec.size()];

	for (size_t i = 0; i < vec.size(); i++)
		tab[i] = (char *) vec.at(i).c_str();

	tab[vec.size()] = NULL;
	return (tab);
}

void	Request::Post(Client *client, Server *server, const std::string &reqInBody)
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

	char	**cgiArgsTab = VecToCharTab(cgiArgsVec);
	char	**cgiEnvpTab = VecToCharTab(cgiEnvpVec);

	Cgi	cgi(*server);
	cgi.Exec(cgiArgsTab, cgiEnvpTab);
	cgi.WriteInput(reqInBody);
	std::string	reqAnswerBody = cgi.ReadOutput();

	delete[] cgiArgsTab;
	delete[] cgiEnvpTab;

	std::string	dataToSend = BuildRequest(reqAnswerBody, "text/plain", _reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
