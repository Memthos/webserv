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

	std::vector<std::string>	cgiEnvp;
	cgiEnvp.push_back("REQUEST_METHOD=POST");
	cgiEnvp.push_back("SCRIPT_FILENAME=" + _reqAnswerParams.first);
	cgiEnvp.push_back("REDIRECT_STATUS=200");
	cgiEnvp.push_back("CONTENT_LENGTH=" + _reqContentData.second);
	cgiEnvp.push_back("CONTENT_TYPE=" + _reqContentData.first);

	if (false == _reqStartLine.second.empty())
		cgiEnvp.push_back("QUERY_STRING=" + _reqStartLine.second);

	std::vector<std::string>	cgiArgs;
	cgiArgs.push_back("/usr/bin/php-cgi");
	cgiArgs.push_back(_reqAnswerParams.first);

	Cgi	cgi(*server);
	cgi.Exec(VecToCharTab(cgiArgs), VecToCharTab(cgiEnvp));
	cgi.WriteInput(reqInBody);
	std::string	reqAnswerBody = cgi.ReadOutput();

	std::string	dataToSend = BuildRequest(reqAnswerBody, "text/plain", _reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
