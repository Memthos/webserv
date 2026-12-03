#include <vector>
#include <string>
#include <sstream>
#include <fstream>

#include "Request.hpp"

void	Request::CreateBoundaryFile(std::stringstream &ss, const std::string &filename)
{
	std::ofstream	file((_requestInFileRealPath + filename).c_str());
	std::streampos	ssPos;
	std::string		curLine;

	if (false == file.is_open())
		throw 500;

	ssPos = ss.tellg();
	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("--" + _boundary + "\r") || 0 == curLine.compare("--" + _boundary + "--\r"))
		{
			ss.seekg(ssPos);
			file.close();
			return ;
		}

		file << curLine << "\n";
		ssPos = ss.tellg();
	}
	file.close();

	std::remove((_requestInFileRealPath + filename).c_str());
	throw 400;
}

void	Request::RemoveBlankSpaces(std::string &data)
{
	size_t	index = 0;

	for (; data[index] == ' ' || data[index] == '\t'; ++index) {}

	data.erase(0, index);
}

std::string	Request::ParseBoundaryHeader(std::string data)
{
	std::string	filename;

	if (0 != data.compare(0, 10, "form-data;"))
		throw 400;

	data.erase(0, 10);
	RemoveBlankSpaces(data);

	while (false == data.empty())
	{
		if (0 == data.compare(0, 6, "name=\"") && data.find('\"', 6) != std::string::npos)
			data.erase(0, data.find('\"', 6) + 1);

		else if (0 == data.compare(0, 10, "filename=\"") && data.find('\"', 10) != std::string::npos)
		{
			filename = data.substr(10, data.find('\"', 10) - 10);
			data.erase(0, data.find('\"', 10) + 1);
		}
		else
			throw 400;

		RemoveBlankSpaces(data);

		if (data[0] == ';')
			data.erase(0, 1);

		RemoveBlankSpaces(data);
	}

	CheckCleanRealPath(filename);
	return (filename);
}

std::string	Request::ParseBoundary(std::stringstream &ss)
{
	std::string	filename;
	std::string	curLine;

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("\r"))
		{
			if (false == filename.empty())
				CreateBoundaryFile(ss, filename);
			return (filename);
		}

		if (curLine[curLine.length() - 1] != '\r')
			throw 400;

		curLine.erase(curLine.length() - 1);
		if (0 == curLine.compare(0, 21, "Content-Disposition: "))
			filename = ParseBoundaryHeader(curLine.substr(21));
	}
	throw 400;
}

std::vector<std::string>	Request::ExecuteMultipartBody()
{
	std::vector<std::string>	createdFiles;
	std::stringstream			ss(_requestInBody);
	std::string					curLine;

	while (std::getline(ss, curLine))
	{
		if (curLine[curLine.length() - 1] != '\r')
			throw 400;
		curLine.erase(curLine.length() - 1, 1);

		if (0 == curLine.compare("--" + _boundary))
		{
			std::string	file = ParseBoundary(ss);
			if (false == file.empty())
			{
				createdFiles.push_back(GetValidLocation().path.GetValue() + file);
			}
		}
		else if (0 == curLine.compare("--" + _boundary + "--"))
		{
			if (createdFiles.size() == 0)
				break ;
			return (createdFiles);
		}
	}
	throw 400;
}
