#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iosfwd>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include <iostream>
#include <sys/stat.h>

#include "Parser.hpp"
#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

static std::vector<char *>	VecToTab(const std::vector<std::string> &vec)
{
	std::vector<char *>	tab;

	for (size_t i = 0; i < vec.size(); i++)
		tab.push_back(const_cast<char *>(vec.at(i).c_str()));

	return (tab);
}

static bool	CheckMultipartExec(const std::string &path, std::string &contType, const t_location &loc)
{
	if (false == loc.sendfile.GetValue())
		return (false);

	struct stat	st;
	if (stat((path).c_str(), &st) != 0 || false == S_ISDIR(st.st_mode))
		return (false);

	std::string	cleanedType = contType.substr(0, contType.find(';'));

	if (cleanedType.find(' ') != std::string::npos)
		cleanedType.erase(cleanedType.find(' '));

	for (size_t i = 0; i < cleanedType.size(); ++i)
		cleanedType[i] = std::tolower(cleanedType[i]);

	if (0 != cleanedType.compare("multipart/form-data"))
		throw 415;

	contType.erase(0, contType.find(';') + 1);
	return (true);
}

static std::string	GetBoundaryName(std::string &reqData)
{
	std::string	boundary;

	if (reqData.find_first_not_of(' ') != 0)
		reqData.erase(0, reqData.find_first_not_of(' '));

	if (reqData.find("boundary=") == std::string::npos)
		return ("");

	boundary = reqData.substr(9);

	if (boundary[0] == '\"')
		boundary.erase(0, 1);

	if (boundary.find('\"') != std::string::npos)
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


static std::string	CreateFile(const std::string &filename, std::stringstream &ss, const std::string &boundary)
{
	std::string		curLine;
	std::ofstream	file(filename.c_str());
	std::streampos	ssPos;

	if (false == file.is_open())
		throw 500;

	ssPos = ss.tellg();
	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare("--" + boundary + "\r") || 0 == curLine.compare("--" + boundary + "--\r"))
		{
			ss.seekg(ssPos);
			break ;
		}
		file << curLine << "\n";
		ssPos = ss.tellg();
	}
	file.close();
	if (0 != curLine.compare("--" + boundary + "\r") || 0 == curLine.compare("--" + boundary + "--\r"))
	{
		std::remove(filename.c_str());
		throw 400;
	}
	return (curLine);
}

static std::vector<std::string>	ExecMultipart(const std::string &boundary, const std::string &reqInBody, const std::string &uploadDir, const size_t root_len)
{
	std::stringstream			ss(reqInBody);
	std::string					curLine;
	std::string					filename;
	std::vector<std::string>	files;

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
			filename.insert(0, uploadDir);
			curLine = CreateFile(filename, ss, boundary);
			filename.erase(0, root_len);
			files.push_back(filename);
		}
		else if (0 == curLine.compare("--" + boundary + "--"))
			break ;
	}
	if (0 != curLine.compare("--" + boundary + "--") || files.size() == 0)
		throw 400;
	return (files);
}

static std::string	GetScriptName(const t_reqData &reqData, const Server &server, const t_location &loc)
{
	std::string	name = reqData.fullFilepath;

	if (name.compare(loc.root.GetValue()) == 0)
		name.erase(0, loc.root.GetValue().length());
	else
		name.erase(0, server.getConfig().root.GetValue().length());

	return (name);
}

std::string	Request::ExecCGI(Server *server, const std::string &reqInBody, const std::string &reqType)
{
	if (-1 == access(_reqData.fullFilepath.c_str(), X_OK))
		throw 403;

	std::vector<std::string>	cgiEnvpVec;
	cgiEnvpVec.push_back("REQUEST_METHOD=" + reqType);
	cgiEnvpVec.push_back("QUERY_STRING=" + _reqData.query);
	cgiEnvpVec.push_back("SCRIPT_NAME=" + GetScriptName(_reqData, getServer(), GetValidLocation()));
	cgiEnvpVec.push_back("SCRIPT_FILENAME=" + _reqData.fullFilepath);
	std::string	requestUri = _reqData.wantedFile;
	if (false == _reqData.query.empty())
		requestUri.append("?" + _reqData.query);
	cgiEnvpVec.push_back("REQUEST_URI=" +requestUri);
	cgiEnvpVec.push_back("SERVER_NAME=" + iptos(getServer().getConfig().host.GetValue()));
	cgiEnvpVec.push_back("SERVER_PORT=" + to_string(getServer().getConfig().listen.GetValue()));
	cgiEnvpVec.push_back("SERVER_PROTOCOL=HTTP/1.1");
	cgiEnvpVec.push_back("SERVER_SOFTWARE=webserv/1.0");
	cgiEnvpVec.push_back("GATEWAY_INTERFACE=CGI/1.1");
	cgiEnvpVec.push_back("REMOTE_ADDR=" + iptos(getClient().getAddress()));

	cgiEnvpVec.push_back("CONTENT_LENGTH=" +  (_reqData.transferEncoding.GetValue() ? to_string(reqInBody.length()) : _reqData.contentLength.GetValue()));
	cgiEnvpVec.push_back("CONTENT_TYPE=" + _reqData.contType.GetValue());

	cgiEnvpVec.push_back("REDIRECT_STATUS=200");


	std::vector<std::string>	cgiArgsVec;
	cgiArgsVec.push_back(GetValidLocation().cgi_pass.GetValue());
	cgiArgsVec.push_back(_reqData.fullFilepath);

	std::vector<char *>	cgiArgsTab = VecToTab(cgiArgsVec);
	cgiArgsTab.push_back(NULL);

	std::vector<char *>	cgiEnvpTab = VecToTab(cgiEnvpVec);
	cgiEnvpTab.push_back(NULL);

	CGI	cgi(*server, 60);
	cgi.exec(cgiArgsTab.data(), cgiEnvpTab.data());
	cgi.sendData(reqInBody);
	server->addCGI(cgi);

	std::string	reqAnswerBody;
	cgi.receiveData(reqAnswerBody);
	return (reqAnswerBody);
}

void	Request::Post(Client *client, Server *server)
{
	std::string	reqAnswerBody;
	std::string	reqInBody;

	if (true == _reqData.execCGI)
	{
		reqInBody = ReadLeftData();
		reqAnswerBody = ExecCGI(server, reqInBody, "POST");
	}
	else if (CheckMultipartExec(_reqData.fullFilepath, _reqData.contType.GetValue(), GetValidLocation()))
	{
		std::string	boundary = GetBoundaryName(_reqData.contType.GetValue());
		if (false == boundary.empty())
		{
			reqInBody = ReadLeftData();
			const std::string	&root = GetValidLocation().root.GetIsSet() ? GetValidLocation().root.GetValue() : server->getConfig().root.GetValue();
			std::vector<std::string>	files = ExecMultipart(boundary, reqInBody, _reqData.fullFilepath, root.length());

			if (files.size() == 1)
				_reqData.fullFilepath = files[0];
			else
			{
				for (size_t i = 0; i < files.size(); ++i)
					reqAnswerBody += files[i] = '\n';
			}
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
