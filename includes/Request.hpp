#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>

# include "Parser.hpp"
# include "Client.hpp"

class	Request;
class	Server;

typedef void (Request::*requestFnptr)(Client*, Server*, const std::string &);

class	Request
{
	private:
		Request();
		Request	&operator=(const Request &other);

		Server								*_server;
		Client								*_client;
		std::string							_data;
		std::string							_type;
		requestFnptr						_requestFn;

		const t_location					*_validLocation;
		std::pair<std::string, std::string>	_reqStartLine;
		std::pair<std::string, std::string>	_reqContentData;
		std::pair<std::string, int> 		_reqAnswerParams;
		bool								_isAutoindex;

		requestFnptr						getRequestFnptr(const std::string &name);

		std::pair<std::string, std::string>	GetReqStartLine(std::string &input);
		std::string							GetContentLength(const std::string &str);
		std::pair<std::string, int>			GetReqAnswerParams(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile);
		std::string 						GetReqAnswerContentType(const std::string &filepath);

		bool								IsValidLocation(const t_location &location, std::string path);
		bool								IsMethodAllowed(const t_location &loc, const std::string &method);
		bool								IsBodyTooLarge(const std::string &contLen, const Server &server);

		void								ReadLeftData();
		std::string							GenerateAutoindexPage();

		std::string							BuildRequest(const std::string &body, const std::string &contentType, const int retCode);
		void								BuildErrorRequestBody(const int code);
		void								AddAdditionalHeaderFlags(std::string &header, const int code);
		std::string							ExecCgi(Server *server, const std::string &reqInBody);

	public:
		Request(Client &client, Server &server);
		Request(const Request &other);
		~Request();

		Server				&getServer() const;
		Client				&getClient() const;
		const std::string	&getData() const;
		const std::string	&getType() const;
		const requestFnptr	&getRequestFn() const;
		const t_location	&getvalidLocation() const;
		void				clearData();

		void	exec();

		void	ParseRequestHeader(const std::string &data, const Server &server);

		void	Get(Client *client, Server *server, const std::string &reqInBody);
		void	Post(Client *client, Server *server, const std::string &reqInBody);
		void	Delete(Client *client, Server *server, const std::string &reqInBody);
};

#endif
