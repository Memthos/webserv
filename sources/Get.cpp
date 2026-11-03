#include <sstream>
#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

void	Request::Get(Client *client, Server *server, const std::string &data)
{

	if (-1 == access(_reqAnswerParams.first.c_str(), R_OK))
		throw 403;

	std::string	dataToSend = BuildRequest(GetFileData(reqAnswerParams.first), GetReqContentType(reqAnswerParams.first), reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
