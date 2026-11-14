#include <unistd.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

void	Request::Redirection(Client *client, Server *server)
{
	std::string	reqAnswerBody;

	if (_reqData.answerCode < 300 || _reqData.answerCode >= 400)
	{
		std::string	fullpath = (!GetValidLocation().root.GetValue().empty() ? GetValidLocation().root.GetValue() : getServer().getConfig().root.GetValue());
		fullpath.append(_reqData.fullFilepath.size() > 0 && _reqData.fullFilepath[0] == '/' ? _reqData.fullFilepath : '/' + _reqData.fullFilepath);

		if (-1 == access(fullpath.c_str(), R_OK))
			throw 403;

		reqAnswerBody = GetFileData(_reqData.fullFilepath);
	}

	ReadLeftData();

	std::string	dataToSend = BuildRequest(reqAnswerBody, GetReqAnswerContentType(_reqData.fullFilepath), _reqData.answerCode);

	server->Send(*client, dataToSend);
}
