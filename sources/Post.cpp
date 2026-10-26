#include "Request.hpp"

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

	while (false == curLine.empty())
		std::getline(requestStringStream, curLine);

	std::string	reqInData;
	std::getline(requestStringStream, reqInData);

	std::pair<std::string, int> reqAnswerParams = GetReqCompleteFilepath(server->getConfig(), server->getConfig().locations.at(index), reqAskedPath);

	Cgi	cgi(*server, *client);
	cgi.Exec(reqAnswerParams.first);
	cgi.SendData(reqInData);
	// std::string	reqOutData = cgi.GetOutput();

	// std::string	dataToSend = BuildRequest(reqOutData, reqAnswerParams);
	// server->Send(*client, dataToSend);
}
