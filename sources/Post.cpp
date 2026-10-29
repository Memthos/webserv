#include "Request.hpp"

char	**VecToCharTab(const std::vector<std::string> &vec)
{
	char	**tab = new char*[vec.size()];

	for (size_t i = 0; i < vec.size(); i++)
		tab[i] = (char *) vec.at(i).c_str();

	tab[vec.size()] = NULL;
	return (tab);
}

void	Request::Post(const Client *client, Server *server, const std::string &data)
{
	std::stringstream	requestStringStream(data);
	std::string			reqAskedPath;
	std::string			reqHeaderArgs;
	std::string			curLine;

	std::getline(requestStringStream, curLine);
	reqAskedPath = GetReqAskedPath("POST", curLine);

	if (reqAskedPath.find('?') != std::string::npos)
	{
		reqHeaderArgs = reqAskedPath.substr(reqAskedPath.find('?'));
		reqAskedPath.erase(reqAskedPath.find('?'));
	}

	std::getline(requestStringStream, curLine);
	if (0 != curLine.compare("Host: " + iptos(server->getAddress()) + ":" + to_string(server->getPort()) + "\r"))
		throw 400;

	size_t	index = 0;
	for (; index < server->getConfig().locations.size(); index++)
	{
		if (IsValidLocation(server->getConfig().locations.at(index), reqAskedPath))
			break ;
	}
	if (index == server->getConfig().locations.size())
		throw 404;
	else if (false == IsMethodAllowed(server->getConfig().locations.at(index), "POST"))
		throw 405;

	while (0 != curLine.compare(0, 14, "Content-Type: "))
		std::getline(requestStringStream, curLine);
	std::string	reqContentType;
	if (0 == curLine.compare(0, 14, "Content-Type: "))
		reqContentType = curLine.substr(14);

	while (0 != curLine.compare(0, 16, "Content-Length: "))
		std::getline(requestStringStream, curLine);
	std::string	ReqContentLength = "0";
	if (0 == curLine.compare(0, 16, "Content-Length: "))
	{
		std::stringstream	ss(curLine.substr(16));

		if (ss >> ReqContentLength)
		{
			std::string	tmp;
			ss >> tmp;
			if (tmp != "\0" || false == ss.eof())
				throw ConfigError("Error at end of Content-Length line");
		}
		else
			throw ConfigError("Overflow on Content-Length line");
	}
		reqContentType = curLine.substr(14);

	while (0 != curLine.compare("\r"))
		std::getline(requestStringStream, curLine);

	std::string	reqInData;
	std::getline(requestStringStream, reqInData);

	std::pair<std::string, int> reqAnswerParams = GetReqCompleteFilepath(server->getConfig(), server->getConfig().locations.at(index), reqAskedPath);

	std::vector<std::string>	cgiEnvp;
	cgiEnvp.push_back("REQUEST_METHOD=POST");
	cgiEnvp.push_back("SCRIPT_FILENAME=" + reqAnswerParams.first);
	cgiEnvp.push_back("REDIRECT_STATUS=200");
	cgiEnvp.push_back("CONTENT_LENGTH=" + ReqContentLength);
	cgiEnvp.push_back("CONTENT_TYPE=" + reqContentType);

	if (false == reqHeaderArgs.empty())
		cgiEnvp.push_back("QUERY_STRING=" + reqHeaderArgs);

	std::vector<std::string>	cgiArgs;
	cgiArgs.push_back("/usr/bin/php-cgi");
	cgiArgs.push_back(reqAnswerParams.first);

	Cgi	cgi(*server);
	cgi.Exec(VecToCharTab(cgiArgs), VecToCharTab(cgiEnvp));
	cgi.WriteInput(reqInData);
	std::string	reqOutData = cgi.ReadOutput(4096);

	std::string	dataToSend = BuildRequest(reqOutData, "text/plain", reqAnswerParams.second);
	server->Send(*client, dataToSend);
}
