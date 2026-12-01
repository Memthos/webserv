#include <unistd.h>
#include <cstdio>

#include "Request.hpp"

void	Request::RequestDELETE()
{

	if (-1 == access(_requestInFileRealPath.c_str(), W_OK))
		throw 403;

	if (0 == std::remove(_requestInFileRealPath.c_str()))
		_requestAnswerCode = 204;
	else
		throw 504;
}
