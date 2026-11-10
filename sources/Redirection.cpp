#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

void	Request::Redirection(Client *client, Server *server)
{
	std::string	reqAnswerBody;

	if (_reqAnswerParams.second < 300 || _reqAnswerParams.second >= 400)
	{
		std::string	fullpath = (!getvalidLocation().root.empty() ? getvalidLocation().root : getServer().getConfig().root);
		fullpath.append(_reqAnswerParams.first.size() > 0 && _reqAnswerParams.first[0] == '/' ? _reqAnswerParams.first : '/' + _reqAnswerParams.first);

		if (-1 == access(fullpath.c_str(), R_OK))
			throw 403;

		reqAnswerBody = GetFileData(_reqAnswerParams.first);
	}

	ReadLeftData();

	std::string	dataToSend = BuildRequest(reqAnswerBody, GetReqAnswerContentType(_reqAnswerParams.first), _reqAnswerParams.second);

	server->Send(*client, dataToSend);
}
