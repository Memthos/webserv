#include <vector>

#include "Request.hpp"

void	Request::RequestPOST()
{
	if (true == _cgi)
	{
		_requestInBody = GetRequestBody();
		CreateCGI(_server);
	}
	else if (true == _sendfile)
	{
		_requestInBody = GetRequestBody();
		std::vector<std::string>	createdFiles = ExecuteMultipartBody();

		if (createdFiles.size() == 1)
			_requestInFileRealPath = createdFiles[0];
		else
		{
			for (size_t i = 0; i < createdFiles.size(); ++i)
				_requestOutBody.append(createdFiles[i] + "\n");
		}
		_requestAnswerCode = 201;
	}
	else
		throw 403;
}
