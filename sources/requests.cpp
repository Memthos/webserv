#include "Server.hpp"

void	Server::Get(const std::string &req_data, const std::string &req_path, const Client &_client)
{
	std::stringstream	ss_req(req_data);
	std::string			line;

	std::getline(ss_req, line);
	std::getline(ss_req, line);
	if (line.length() < 15 ||  0 != line.compare(0, 6, "Host: "))
		throw 400;
	line.erase(0, 6);
	if (std::string::npos != line.find_last_of("\n\r"))
		line.erase(line.find_last_of("\n\r"));
	if (std::string::npos == line.find_first_of(':'))
		throw 400;
	if (0 != line.compare(0, line.find_first_of(':'), iptos(_address)))
		throw 400;
	line.erase(0, line.find_first_of(':') + 1);
	if (0 != line.compare(0, line.length(), to_string(_port)))
		throw 400;

	size_t	i = 0;
	for (; i < _config.locations.size(); i++)
	{
		if (_config.locations.at(i).path == req_path)
			break ;
	}
	if (_config.locations.at(i).path != req_path)
		throw 404;

	std::string	filepath;
	int			code = 200;

	if (true == _config.locations.at(i).root.empty())
		filepath = _config.root;
	else
		filepath = _config.locations.at(i).root;
	if (true == _config.locations.at(i).redirection.empty())
		filepath.append(_config.locations.at(i).index);
	else
	{
		code = _config.locations.at(i).redirection.begin()->first;
		filepath.append(_config.locations.at(i).redirection.begin()->second);
	}

	std::ifstream    	file;
	std::stringstream	ss_file;

	file.open(filepath.c_str());
	if (false == file.is_open())
		throw 404;
	ss_file << file.rdbuf();

	std::string	data = "HTTP/1.1 ";
	data.append(to_string(code) + " \n");
	data.append("Content-Type: text/html\n");
	data.append("Content-Length: " + to_string(ss_file.str().length()) + "\n\n");
	data.append(ss_file.str());

	Send(_client, data);
}
