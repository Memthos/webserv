#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>

# include "Parser.hpp"
# include "Client.hpp"

class	Request;
class	Server;

typedef struct s_reqData
{
	ssize_t		_reqStartSize;
	ssize_t		_reqHeaderSize;

	std::string	wantedFile;
	std::string	query;

	std::string	contType;
	std::string	contLen;
	std::string	transEncod;
	std::string	contTrans;

	std::string	fullFilepath;
	int			answerCode;

	bool		autoindex;
	bool		closeConnection;
}	t_reqData;

typedef void (Request::*requestFnptr)(Client*, Server*);

class	Request
{
	private:
		Request();
		Request	&operator=(const Request &other);

		Server				*_server;
		Client				*_client;
		std::string			_data;
		std::string			_type;
		requestFnptr		_requestFn;

		const t_location	*_validLocation;
		t_reqData			_reqData;

		requestFnptr		getRequestFnptr(const std::string &name);

		void				GetReqStartLine(std::string &input);
		void				GetContentLength(const std::string &str);
		std::string 		GetReqAnswerContentType(const std::string &filepath);
		void				CheckRealPath(const std::string &str);

		void				GetCompletePathGetRequest(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile);
		void				GetCompletePathPostRequest(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile);

		bool				IsValidLocation(const t_location &location, std::string path);
		bool				IsMethodAllowed(const t_location &loc, const std::string &method);
		bool				IsBodyTooLarge(const std::string &contLen, const Server &server);
		bool				CheckMultipartHeader(const std::string &str);

		void				ReadLeftData();
		std::string			GenerateAutoindexPage();
		void				Redirection(Client *client, Server *server);
		void				Multipart(const std::string &boundary, const std::string &reqInBody);

		std::string			BuildRequest(const std::string &body, const std::string &contentType, const int retCode);
		void				SendErrorRequest(const int code);
		void				AddAdditionalHeaderFlags(std::string &header, const int code);
		std::string			ExecCgi(Server *server, const std::string &reqInBody);

	public:
		Request(Client &client, Server &server);
		Request(const Request &other);
		~Request();

		Server				&getServer() const;
		Client				&getClient() const;
		const std::string	&getData() const;
		const std::string	&getType() const;
		const requestFnptr	&getRequestFn() const;
		const t_location	&GetValidLocation() const;
		void				clearData();

		void	exec();

		void	ParseRequestHeader(const std::string &data, const Server &server);

		void	Get(Client *client, Server *server);
		void	Post(Client *client, Server *server);
		void	Delete(Client *client, Server *server);
};

#endif
