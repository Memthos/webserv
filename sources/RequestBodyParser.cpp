#include <string>
#include <sstream>
#include <ctime>

#include "Request.hpp"
#include "Client.hpp"
#include "Server.hpp"

size_t	Request::GetCurrentBodySize()
{
	ReadData('\n');

	std::string	hexaLine = getData().substr(0, getData().find('\n'));
	_pendingData.erase(0, getData().find('\n') + 1);

	if (hexaLine[hexaLine.length() - 1] != '\r')
	{
		_closeConnection = true;
		throw 400;
	}

	if (hexaLine.find(';') != std::string::npos)
		hexaLine.erase(0, hexaLine.find(';') + 1);
	else
	 	hexaLine.erase(hexaLine.length() - 1);

	if (hexaLine.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos)
	{
		_closeConnection = true;
		throw 400;
	}

	size_t	size = 0;
	size_t	digit;

	for (size_t i = 0; i < hexaLine.length(); ++i)
	{
		if (hexaLine[i] >= '0' && hexaLine[i] <= '9')
			digit = (hexaLine[i] - '0');
		else if (hexaLine[i] >= 'A' && hexaLine[i] <= 'F')
			digit = (hexaLine[i] - 'A' + 10);
		else
			digit = (hexaLine[i] - 'a' + 10);

		size = size * 16 + digit;

		if (IsBodyTooLarge(size))
		{
			_closeConnection = true;
			throw 413;
		}
	}

	return (size);
}

void	Request::RemoveTransferEncodingTrailers()
{
	std::stringstream	ss(getData());
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("\r"))
			break ;
		if (curLine.find(":") != std::string::npos && curLine[curLine.length() - 1] != '\r')
		{
			if (curLine[curLine.length() - 1] != '\r')
			{
				_closeConnection = true;
				throw 400;
			}
			_pendingData.erase(0, getData().find('\n'));
		}
	}
}

void	Request::CheckCRLF()
{
	ReadData("\r\n");
	RemoveTransferEncodingTrailers();
	if (0 != getData().compare(0, 2, "\r\n"))
	{
		_closeConnection = true;
		throw 400;
	}

	_pendingData.erase(0, getData().find('\n') + 1);
}

std::string	Request::GetTransferEncodingBodies()
{
	std::string	data;
	size_t		totalBodiesSize = 0;
	size_t		currentBodySize = 0;

	while (true)
	{
		currentBodySize = GetCurrentBodySize();
		if (currentBodySize == 0)
		{
			CheckCRLF();
			break ;
		}

		totalBodiesSize += currentBodySize;
		if (IsBodyTooLarge(totalBodiesSize))
		{
			_closeConnection = true;
			throw 413;
		}

		ReadData(currentBodySize);
		data.append(getData().substr(0, currentBodySize));
		_pendingData.erase(0, currentBodySize);
		CheckCRLF();
	}
	if (false == getData().empty())
		getClient().addData(getData());

	return (data);
}

void	Request::ReadData(const std::string &input)
{
	time_t		timeout = time(NULL) + 3;

	while (getData().find(input) == std::string::npos)
	{
		if (time(NULL) > timeout)
		{
			_closeConnection = true;
			throw 408;
		}
		getServer().Receive(getClient());
		_pendingData.append(getClient().getData());
		getClient().clearData();
	}
}

void	Request::ReadData(const char c)
{
	time_t		timeout = time(NULL) + 3;

	while (getData().find(c) == std::string::npos)
	{
		if (time(NULL) > timeout)
		{
			_closeConnection = true;
			throw 408;
		}
		getServer().Receive(getClient());
		_pendingData.append(getClient().getData());
		getClient().clearData();
	}
}

void	Request::ReadData(const size_t wantedBodyBytes)
{
	time_t		timeout = time(NULL) + 3;

	while (getData().length() < wantedBodyBytes)
	{
		if (time(NULL) > timeout)
		{
			_closeConnection = true;
			throw 408;
		}
		getServer().Receive(getClient());
		_pendingData.append(getClient().getData());
		getClient().clearData();
	}
}

std::string	Request::GetRequestBody()
{
	std::string	data;

	if (true == _expect)
		SendRequest(100);

	if (true == _chunkedRequest)
		return (GetTransferEncodingBodies());

	ReadData(_requestInContentLength);

	if (_requestInFullSize - _requestInHeadersSize == _requestInContentLength)
		return (getData());

	data = getData().substr(0, _requestInContentLength);
	getClient().addData(getData().substr(_requestInContentLength));

	return (data);
}
