#include "Request.hpp"

static void	requestGet(const Client *client, const Server *server, const std::string data)
{
	std::stringstream	requestStringStream(data);
	std::string			path = data.substr(4, data.find(" ", 5) - 4);
	std::string			line;

	std::getline(requestStringStream, line);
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

	size_t	i = 0;
	for (; i < server->getConfig().locations.size(); i++)
	{
		if (server->getConfig().locations.at(i).path == path)
			break ;
	}
	if (server->getConfig().locations.at(i).path != path)
		throw 404;

	std::string	filepath;
	int			code = 200;

	if (true == server->getConfig().locations.at(i).root.empty())
		filepath = server->getConfig().root;
	else
		filepath = server->getConfig().locations.at(i).root;
	if (true == server->getConfig().locations.at(i).redirection.empty())
		filepath.append(server->getConfig().locations.at(i).index);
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
	dataToSend.append("Content-Type: text/html\n");
	dataToSend.append("Content-Length: " + to_string(ss_file.str().length()) + "\n\n");
	dataToSend.append(ss_file.str());

	server->Send(*client, dataToSend);
}

requestFnptr	getRequestFnptr(const std::string &name)
{
	size_t index;
	const std::pair<std::string, requestFnptr>	requests[] = {std::pair<std::string, requestFnptr>("GET", &requestGet)};
	size_t	size = sizeof(requests) / sizeof(requests[0]);

	for (index = 0; index < size; ++index)
	{
		if (0 == requests[index].first.compare(name))
			break;
	}
	if (index >= size)
		return (NULL);
	return (requests[index].second);
}
