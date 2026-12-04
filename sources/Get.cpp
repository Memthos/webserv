#include <unistd.h>

#include "Request.hpp"
#include "utils.hpp"

void	Request::RequestGET()
{
	if (-1 == access(_requestInFileRealPath.c_str(), R_OK))
		throw 403;

	GetRequestBody();

	if (true == _cgi)
		CreateCGI(_server);
	else if (true == _autoindex)
		_requestOutBody = GenerateAutoindexPage();
	else
		_requestOutBody = GetFileData(_requestInFileRealPath);
}
