#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iosfwd>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include <iostream>

#include "Parser.hpp"
#include "Request.hpp"
#include "Server.hpp"

static std::vector<char *>	VecToTab(const std::vector<std::string> &vec)
{
	std::vector<char *>	tab;

	for (size_t i = 0; i < vec.size(); i++)
		tab.push_back(const_cast<char *>(vec.at(i).c_str()));

	return (tab);
}

static bool	ShouldExecCgi(const std::string s, const t_location loc)
{
	if (s.find('.') == std::string::npos)
		return (false);
	if (0 != s.compare(s.find_last_of('.'), 4, ".php"))
		return (false);
	if (false == loc.cgi_pass.GetIsSet())
		return (false);
	return (true);
}

static std::string	GetBoundaryName(const std::string &reqData)
{
	std::string	boundary;

	if (reqData.find("boundary=\"") == std::string::npos)
		return ("");
	boundary = reqData.substr(reqData.find("boundary=\"") + 10);

	if (boundary.find('\"') == std::string::npos)
		return ("");
	boundary.erase(boundary.find('\"'));

	return (boundary);
}

std::string	CheckContentDispo(std::string &data)
{
	std::string	filename;

	if (0 != data.compare(0, 10, "form-data;"))
		throw 400;
	data.erase(0, 10);
	if (data[0] == ' ')
		data.erase(0, 1);

	while (true)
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

		size_t	pos = 0;
		while (pos < data.length() && (data[pos] == ' ' || data[pos] == '\t'))
			++pos;
		if (pos >= data.length())
			break ;
		else if (data[pos] == ';')
			++pos;
		while (pos < data.length() && (data[pos] == ' ' || data[pos] == '\t'))
			++pos;
		data.erase(0, pos);
	}
	return (filename);
}

static std::string	ParseBoundaryHeader(std::stringstream &ss)
{
	std::string	curLine;
	std::string	contDispo;
	std::string	filename;

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("\r"))
			break ;
		if (curLine[curLine.length() - 1] != '\r')
			throw 400;
		curLine.erase(curLine.length() - 1);
		if (0 == curLine.compare(0, 21, "Content-Disposition: "))
			contDispo = curLine.substr(21);
	}
	if (0 != curLine.compare("\r"))
		throw 400;

	filename = CheckContentDispo(contDispo);
	return (filename);
}


static std::string	CreateFile(const std::string &filename, std::stringstream &ss)
{
	std::string		curLine;
	std::ofstream	file(filename.c_str());
	std::streampos	ssPos;

	if (false == file.is_open())
		throw 500;

	ssPos = ss.tellg();
	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("\r"))
		{
			ss.seekg(ssPos);
			break ;
		}
		file << curLine << "\n";
		ssPos = ss.tellg();
	}
	file.close();
	if (curLine != "\r")
	{
		std::remove(filename.c_str());
		throw 400;
	}
	return (curLine);
}

void	Request::Multipart(const std::string &boundary, const std::string &reqInBody)
{
	std::stringstream	ss(reqInBody);
	std::string			curLine;
	std::string			filename;
	bool				createdFile = false;

	while (std::getline(ss, curLine))
	{
		if (curLine[curLine.length() - 1] != '\r')
			throw 400;
		curLine.erase(curLine.length() - 1);
		if (0 == curLine.compare("--" + boundary))
		{
			filename = ParseBoundaryHeader(ss);
			if (filename.empty())
				continue ;
			filename.insert(0, _reqData.fullFilepath);
			curLine = CreateFile(filename, ss);
			createdFile = true;
		}
		else if (0 == curLine.compare("--" + boundary + "--"))
			break ;
	}
	if (0 != curLine.compare("--" + boundary + "--") || false == createdFile)
	{
		throw 400;
	}
}

std::string	Request::ExecCgi(Server *server, const std::string &reqInBody)
{
	if (-1 == access(_reqData.fullFilepath.c_str(), X_OK))
		throw 403;

	std::vector<std::string>	cgiEnvpVec;
	cgiEnvpVec.push_back("REQUEST_METHOD=POST");
	cgiEnvpVec.push_back("SCRIPT_FILENAME=" + _reqData.fullFilepath);
	cgiEnvpVec.push_back("REDIRECT_STATUS=200");
	cgiEnvpVec.push_back("CONTENT_LENGTH=" + _reqData.contLen);
	cgiEnvpVec.push_back("CONTENT_TYPE=" + _reqData.contType);
	cgiEnvpVec.push_back(NULL);

	if (false == _reqData.query.empty())
		cgiEnvpVec.push_back("QUERY_STRING=" + _reqData.query);

	std::vector<std::string>	cgiArgsVec;
	cgiArgsVec.push_back(GetValidLocation().cgi_pass.GetValue());
	cgiArgsVec.push_back(_reqData.fullFilepath);
	cgiArgsVec.push_back(NULL);

	std::vector<char *>	cgiArgsTab = VecToTab(cgiArgsVec);
	std::vector<char *>	cgiEnvpTab = VecToTab(cgiEnvpVec);


	Cgi	cgi(*server);
	cgi.Exec(cgiArgsTab.data(), cgiEnvpTab.data());
	cgi.WriteInput(reqInBody);
	std::string	reqAnswerBody = cgi.ReadOutput();

	return (reqAnswerBody);
}

void	Request::Post(Client *client, Server *server)
{
	std::string	reqAnswerBody;

	GetCompletePathPostRequest(server->getConfig(), GetValidLocation(), _reqData.wantedFile);
	CheckRealPath(_reqData.fullFilepath);

	ReadLeftData();

	if (ShouldExecCgi(_reqData.fullFilepath, GetValidLocation()))
		reqAnswerBody = ExecCgi(server, getData());
	else if (true == GetValidLocation().sendfile.GetValue())
	{
		std::string	boundary = GetBoundaryName(_reqData.contType);
		if (false == boundary.empty())
		{
			Multipart(boundary, getData());
			_reqData.answerCode = 201;
		}
		else
			throw 400;
	}
	else
		throw 403;

	std::string	dataToSend = BuildRequest(reqAnswerBody, "text/plain", _reqData.answerCode);

	server->Send(*client, dataToSend);
}
