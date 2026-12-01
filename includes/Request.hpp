#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>

# include "Parser.hpp"
# include "Client.hpp"

class	Request;
class	Server;
class	Client;

typedef struct s_reqData
{
	std::string					fullFilepath;
	int							answerCode;

	bool						execCGI;
	bool						autoindex;

	std::vector<std::string>	answerHeaders;
}	t_reqData;

typedef void (Request::*requestFnptr)(Client*, Server*);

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

		const t_location					*_validRequestLocation;

		bool								_closeConnection;
		bool								_chunkedRequest;
		bool								_expect;
		bool								_cgi;
		bool								_autoindex;
		bool								_sendfile;

		size_t								_requestInFullSize;
		size_t								_requestInHeadersSize;
		std::map<std::string, std::string>	_requestInHeaders;

		std::string							_requestInFile;
		std::string							_requestInQuery;

		size_t								_requestInContentLength;

		std::string							_requestInFileRealPath;

		requestFnptr		getRequestFnptr(const std::string &name);

		void				GetReqStartLine(std::string &input);
		void				GetContentLength(const std::string &str);
		std::string 		GetReqAnswerContentType(const std::string &filepath);
		void				GetReqCompletePath(const t_config &serverConf, const t_location &loc, const std::string &reqAskedFile);

		void				CheckRealPath(const std::string &str);
		bool				ShouldExecCGI(const std::string &path, const t_location &loc);

		bool				IsValidLocation(const t_location &location, std::string path);
		bool				IsMethodAllowed(const t_location &loc, const std::string &method);
		bool				IsBodyTooLarge(const std::string &contentLength, const Server &server);
		void				RemoveTransferEncodingTrailers();

		std::string			ReadLeftData();
		void				ReadNBytes(const size_t wantedBodyBytes);
		std::string			ReadTransferEncodingBodies();
		size_t				GetTransferEncodingBodySize();
		void				CheckCRLF();
		bool				FormateLine(std::stringstream &ss, std::string &line, t_reqData &reqData, std::string &data, const int code);
		void				ParseAnswerBody(std::string &data, t_reqData &reqData);
		std::string			GenerateAutoindexPage();
		void				Redirection(Client *client, Server *server);

		std::string			BuildRequest(const std::string &body, const std::string &contentType, const int retCode);
		void				AddAdditionalHeaderFlags(std::string &header, const int code, const std::string &body);
		std::string			ExecCGI(Server *server, const std::string &reqInBody, const std::string &reqType);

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
		void				SetCloseConnection(const bool value);
		void				clearData();

		void	exec();

		void	ParseRequestHeader(const std::string &data, const Server &server);

		void	SendSpecialRequest(const int code);

		void	Get(Client *client, Server *server);
		void	Post(Client *client, Server *server);
		void	Delete(Client *client, Server *server);
};

#endif
