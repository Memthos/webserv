#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

void	Request::Get(Client *client, Server *server, const std::string &reqInBody)
{
	(void) reqInBody;

	if (-1 == access(_reqAnswerParams.first.c_str(), R_OK))
		throw 403;

	std::string	reqAnswerBody = GetFileData(_reqAnswerParams.first);
	std::string	dataToSend = BuildRequest(reqAnswerBody, GetReqAnswerContentType(_reqAnswerParams.first), _reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
