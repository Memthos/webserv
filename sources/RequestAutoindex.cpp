#include <string>
#include <sstream>
#include <iomanip>
#include <sys/stat.h>
#include <dirent.h>

#include "Request.hpp"

static std::string	PadData(const std::string &data, const int padding, const std::string &fontSize)
{
	std::stringstream	ss;

	ss << std::left << std::setw(padding) << data;

	return ("<pre><font size=\"" + fontSize + "\">" + ss.str() + "</font></pre>");
}

static std::string	GetFileSize(const std::string &filepath)
{
	struct stat	st;

	if (stat((filepath).c_str(), &st) != 0 || S_ISDIR(st.st_mode))
		return (PadData(std::string(20, ' '), 20, "4"));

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

	return (PadData(dataMerged.str(), 20, "4"));
}

std::string	Request::GenerateAutoindexPage()
{
	std::string	body;
	body.append("<!DOCTYPE HTML>\n");
	body.append("<html lang=\"en\">\n");
	body.append("<head>\n");
	body.append("<meta charset=\"utf-8\">\n");
	body.append("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n");
	body.append("<title>Index of " + _requestInFileRealPath + "</title>\n");
	body.append("</head>\n");
	body.append("<body>\n");
	body.append("<h1>Index of " + _requestInFileRealPath + "</h1>\n");
	body.append("<table>\n");
	body.append("<tr><th valign='top'></th><th>Name</th><th align='right'>Size</th></tr>\n");
	body.append("<tr><th colspan='5'><hr></th></tr>\n");

	DIR	*dir;
	struct dirent	*curFile;

	dir = opendir(_requestInFileRealPath.c_str());
	if (NULL == dir)
		throw 500;

	curFile = readdir(dir);
	while (NULL != curFile)
	{
		std::string	curFilename(curFile->d_name);
		std::string	fullpath = _requestInFileRealPath + curFilename;
		std::string	bodyLine;

		bodyLine.append("<tr><td valign='top'></td>\n");
		bodyLine.append("<td><b>" + PadData(curFilename, 50, "5") + "</b></td>\n");

		if(curFilename == "." || curFilename == "..")
		{
			curFile = readdir(dir);
			continue ;
		}

		bodyLine.append("<td align='right'>");
		bodyLine.append(GetFileSize(fullpath) + "</td></tr>\n");

		body.append(bodyLine);
		curFile = readdir(dir);
	}
	body.append("</table>\n");
	body.append("</body>\n");

	return (body);
}
