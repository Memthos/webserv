#include "Request.hpp"

void	Request::Get(const Client *client, Server *server, const std::string &data)
{
	std::stringstream	requestStringStream(data);
	std::string			reqAskedPath;
	std::string			curLine;

	std::getline(requestStringStream, curLine);
	reqAskedPath = GetReqAskedPath("GET", curLine);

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
	else if (false == IsMethodAllowed(server->getConfig().locations.at(index), "GET"))
		throw 405;

	std::pair<std::string, int> reqAnswerParams = GetReqCompleteFilepath(server->getConfig(), server->getConfig().locations.at(index), reqAskedPath);

	std::string	dataToSend = BuildRequest(GetFileData(reqAnswerParams.first), GetReqContentType(reqAnswerParams.first), reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
