#include <unistd.h>
#include <cstdio>

#include "Request.hpp"
#include "Server.hpp"

void	Request::Delete(Client *client, Server *server)
{
	if (-1 == access(_reqData.fullFilepath.c_str(), W_OK))
		throw 403;

	if (0 == std::remove(_reqData.fullFilepath.c_str()))
		_reqData.answerCode = 204;
	else
		_reqData.answerCode = 500;

	std::string	dataToSend = BuildRequest("", GetReqAnswerContentType(_reqData.fullFilepath), _reqData.answerCode);

	server->Send(*client, dataToSend);
}
