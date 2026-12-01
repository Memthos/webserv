#include <iomanip>
#include <sstream>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

#include "Request.hpp"
#include "Server.hpp"
#include "utils.hpp"

static std::string	getFileSize(const std::string &filepath)
{
	struct stat	st;

	if (stat((filepath).c_str(), &st) != 0 || S_ISDIR(st.st_mode))
		return ("<pre><font size=\"4\">                   -</font></pre>");

	double	fileSize = (double)st.st_size;
	std::string	unit = "o";

	if (fileSize >= 1024)
	{
		fileSize /= 1024;
		unit = "Ko";

		if (fileSize >= 1024)
		{
			fileSize /= 1024;
			unit = "Mo";

			if (fileSize >= 1024)
			{
				fileSize /= 1024;
				unit = "Go";
			}
		}
	}

	std::stringstream	dataMerged;
	dataMerged << std::fixed << std::setprecision(unit[1] == '\0' ? 0 : 1) << fileSize << " " << unit;

	std::stringstream	sizeFormatted;
	sizeFormatted << std::right << std::setw(20) << dataMerged.str();

	return ("<pre><font size=\"4\">" + sizeFormatted.str() + "</font></pre>");
}

static std::string	PadFilename(const std::string &filename)
{
	std::stringstream	ss;

	ss << std::left << std::setw(50) << filename;

	return ("<pre><font size=\"5\">" + ss.str() + "</font></pre>");
}

std::string	Request::GenerateAutoindexPage()
{
	std::string	body;
	body.append("<!DOCTYPE HTML>\n");
	body.append("<html lang=\"en\">\n");
	body.append("<head>\n");
	body.append("<meta charset=\"utf-8\">\n");
	body.append("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n");
	body.append("<title>Index of " + _reqData.fullFilepath + "</title>\n");
	body.append("</head>\n");
	body.append("<body>\n");
	body.append("<h1>Index of " + _reqData.fullFilepath + "</h1>\n");
	body.append("<table>\n");
	body.append("<tr><th valign='top'></th><th>Name</th><th align='right'>Size</th></tr>\n");
	body.append("<tr><th colspan='5'><hr></th></tr>\n");

	DIR	*dir;
	struct dirent	*curFile;

	dir = opendir(_reqData.fullFilepath.c_str());
	if (NULL == dir)
		throw 500;

	curFile = readdir(dir);
	while (NULL != curFile)
	{
		std::string	curFilename(curFile->d_name);
		std::string	fullpath = _reqData.fullFilepath + (_reqData.fullFilepath[_reqData.fullFilepath.length() - 1] != '/' ? "/" : "") + curFilename;
		std::string	bodyLine;

		bodyLine.append("<tr><td valign='top'></td>\n");
		bodyLine.append("<td><b>" + PadFilename(curFilename) + "</b></td>\n");

		if(curFilename == "." || curFilename == "..")
		{
			curFile = readdir(dir);
			continue ;
		}

		bodyLine.append("<td align='right'>");
		bodyLine.append(getFileSize(fullpath) + "</td></tr>\n");

		body.append(bodyLine);
		curFile = readdir(dir);
	}
	body.append("</table>\n");
	body.append("</body>\n");

	return (body);
}

void	Request::Get(Client *client, Server *server)
{
	std::string	reqAnswerBody;

	ReadLeftData();

	if (-1 == access(_reqData.fullFilepath.c_str(), R_OK))
		throw 403;

	if (_reqData.execCGI)
	{
		reqAnswerBody = ExecCGI(server, "", "GET");
		if (true == reqAnswerBody.empty())
			_reqData.answerCode = 502;
	}
	else if (_reqData.autoindex)
		reqAnswerBody = GenerateAutoindexPage();
	else
		reqAnswerBody = GetFileData(_reqData.fullFilepath);

	_reqData.contType.SetValue(GetReqAnswerContentType(_reqData.fullFilepath));
	ParseAnswerBody(reqAnswerBody, _reqData);
	std::string	dataToSend = BuildRequest(reqAnswerBody, _reqData.contType.GetValue(), _reqData.answerCode);

	server->Send(*client, dataToSend);
}
