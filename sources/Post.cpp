#include <sstream>
#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

char	**VecToCharTab(const std::vector<std::string> &vec)
{
	char	**tab = new char*[vec.size()];

	for (size_t i = 0; i < vec.size(); i++)
		tab[i] = (char *) vec.at(i).c_str();

	tab[vec.size()] = NULL;
	return (tab);
}

void	Request::Post(Client *client, Server *server, const std::string &data)
{
	std::vector<std::string>	cgiEnvp;
	cgiEnvp.push_back("REQUEST_METHOD=POST");
	cgiEnvp.push_back("SCRIPT_FILENAME=" + reqAnswerParams.first);
	cgiEnvp.push_back("REDIRECT_STATUS=200");
	cgiEnvp.push_back("CONTENT_LENGTH=" + reqContentLength);
	cgiEnvp.push_back("CONTENT_TYPE=" + reqContentType);

	if (false == reqHeaderArgs.empty())
		cgiEnvp.push_back("QUERY_STRING=" + reqHeaderArgs);

	std::vector<std::string>	cgiArgs;
	cgiArgs.push_back("/usr/bin/php-cgi");
	cgiArgs.push_back(reqAnswerParams.first);

	Cgi	cgi(*server);
	cgi.Exec(VecToCharTab(cgiArgs), VecToCharTab(cgiEnvp));
	cgi.WriteInput(reqInData);
	std::string	reqOutData = cgi.ReadOutput();

	std::string	dataToSend = BuildRequest(reqOutData, "text/plain", reqAnswerParams.second);
	server->Send(*client, dataToSend);
}
