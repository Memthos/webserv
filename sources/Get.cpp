#include "Request.hpp"

static bool	containPath(const t_location &location, std::string path)
{
	if (0 == path.compare(0, location.path.length(), location.path))
		return (true);
	else if (0 == location.path.compare("~") && std::string::npos != path.find('.'))
	{
		std::string	ext = path.substr(path.find('.'));
		for (size_t i = 0; i < location.extensions.size(); i++)
		{
			if (0 == ext.compare(location.extensions.at(i)))
				return (true);
		}
	}
	return (false);
}

static std::string	GetContentType(const std::string &filepath)
{
	std::string	ext = filepath.substr(filepath.find_last_of('.'));

	if (0 == ext.compare(".png"))
		return ("image/png");
	else if (0 == ext.compare(".jpg"))
		return ("image/jpg");
	else if (0 == ext.compare(".css"))
		return ("text/css");
	else if (0 == ext.compare(".js"))
		return ("text/javascript");
	else if (0 == ext.compare(".woff"))
		return ("font/woff");
	else if (0 == ext.compare(".html"))
		return ("text/html");
	std::cout << "EXT: " << ext << std::endl;
	return ("text/plain");
}

void	Request::Get(const Client *client, const Server *server, const std::string &data)
{
	std::stringstream	requestStringStream(data);
	std::string			path;
	std::string			line;

	std::getline(requestStringStream, line);
	if (line.find(' ') != std::string::npos && line.find(' ') + 1 <= line.length())
		path = line.erase(0, line.find(' ') + 1);
	else
		throw 400;
	if (line.find(' ') != std::string::npos)
		path.erase(path.find(' '), path.length());
	else
		throw 400;
	if (path.find('?') != std::string::npos)
		path.erase(path.find('?'));

	std::getline(requestStringStream, line);
	if (line.length() < 15 ||  0 != line.compare(0, 6, "Host: "))
		throw 400;
	line.erase(0, 6);
	if (std::string::npos != line.find_last_of("\n\r"))
		line.erase(line.find_last_of("\n\r"));
	if (std::string::npos == line.find_first_of(':'))
		throw 400;
	if (0 != line.compare(0, line.find_first_of(':'), iptos(server->getAddress())))
		throw 400;
	line.erase(0, line.find_first_of(':') + 1);
	if (0 != line.compare(0, line.length(), to_string(server->getPort())))
		throw 400;

	size_t	i;
	for (i = 0; i < server->getConfig().locations.size(); i++)
	{
		if (containPath(server->getConfig().locations.at(i), path))
			break ;
	}
	if (i == server->getConfig().locations.size())
		throw 404;

	std::string	filepath;
	int			code = 200;

	if (true == server->getConfig().locations.at(i).root.empty())
		filepath = server->getConfig().root;
	else
		filepath = server->getConfig().locations.at(i).root;
	if (true == server->getConfig().locations.at(i).redirection.empty())
	{
		struct stat	st;
		std::string	tmp = filepath + path;
		if (stat(tmp.c_str(), &st) != 0)
			throw 404;
		if (S_ISDIR(st.st_mode))
		{
			if (true == server->getConfig().locations.at(i).index.empty())
				filepath.append(server->getConfig().index);
			else
				filepath.append(server->getConfig().locations.at(i).index);
		}
		else
			filepath = tmp;
	}
	else
	{
		code = server->getConfig().locations.at(i).redirection.begin()->first;
		filepath.append(server->getConfig().locations.at(i).redirection.begin()->second);
	}

	std::ifstream    	file;
	std::stringstream	ss_file;

	file.open(filepath.c_str());
	if (false == file.is_open())
		throw 404;
	ss_file << file.rdbuf();

	std::string	dataToSend = "HTTP/1.1 ";
	dataToSend.append(to_string(code) + " \n");
	dataToSend.append("Content-Type: ");
	dataToSend.append(GetContentType(filepath) + "\n");
	dataToSend.append("Content-Length: " + to_string(ss_file.str().length()) + "\n\n");
	dataToSend.append(ss_file.str());

	server->Send(*client, dataToSend);
}
