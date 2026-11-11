#include <cstddef>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

#include "Request.hpp"
#include "Server.hpp"

static std::vector<char *>	VecToTab(const std::vector<std::string> &vec)
{
	std::vector<char *>	tab;

	for (size_t i = 0; i < vec.size(); i++)
		tab.push_back(const_cast<char *>(vec.at(i).c_str()));

	return (tab);
}

static bool	ShouldExecCgi(const std::string s)
{
	if (s.find('.') == std::string::npos)
		return (false);
	if (0 != s.compare(s.find_last_of('.'), 4, ".php"))
		return (false);
	return (true);
}

static std::string	GetBoundary(const std::string &reqData)
{
	std::string	boundary;

	if (0 == reqData.compare(0, 30, "multipart/form-data; boundary="))
		boundary = reqData.substr(30, reqData.length() - 31);
	return (boundary);
}

// Content-Type: multipart/form-data; boundary=----geckoformboundaryaa7531c1af791c304f6e0ab05b51211a

// ------geckoformboundaryaa7531c1af791c304f6e0ab05b51211a
// Content-Disposition: form-data; name="file"; filename="compile_flags.txt"
// Content-Type: text/plain

// -Wall
// -Wextra
// -Werror
// -std=c++98
// -g
// -Iincludes/

// ------geckoformboundaryaa7531c1af791c304f6e0ab05b51211a--

void	Request::UploadFile(const std::string &boundary, const std::string &reqInBody)
{
	std::stringstream	ss(reqInBody);
	std::string			curLine;

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare(boundary + "\r"))
			break ;
	}
	if (0 != curLine.compare(boundary + "\r"))
		throw 400;

	std::string	contDispo;
	std::string	contType;
	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare(0, 21, "Content-Disposition: "))
			contDispo = curLine.substr(21);
		else if (0 == curLine.compare(0, 14, "Content-Type: "))
			contType = curLine.substr(14);
		if (0 == curLine.compare("\r"))
			break ;
	}

	while (std::getline(ss, curLine))
	{
		if (0 == curLine.compare(boundary + "--\r"))
			break ;
	}
	if (0 != curLine.compare(boundary + "--\r"))
		throw 400;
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

	if (false == _reqData.query.empty())
		cgiEnvpVec.push_back("QUERY_STRING=" + _reqData.query);

	std::vector<std::string>	cgiArgsVec;
	cgiArgsVec.push_back("/usr/bin/php-cgi");
	cgiArgsVec.push_back(_reqData.fullFilepath);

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

	if (true == _reqData.contLen.empty())
	{
		_reqData.closeConnection = true;
		throw 411;
	}

	ReadLeftData();

	if (ShouldExecCgi(_reqData.fullFilepath))
		reqAnswerBody = ExecCgi(server, getData());
	else if (true == GetValidLocation().sendfile.second)
	{
		std::string	boundary = GetBoundary(_reqData.contType);
		if (false == boundary.empty())
			UploadFile(boundary, getData());
		else
			throw 400;
	}
	else
		throw 405;

	std::string	dataToSend = BuildRequest(reqAnswerBody, "text/plain", _reqData.answerCode);

	server->Send(*client, dataToSend);
}
