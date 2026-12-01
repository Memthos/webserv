#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>

# include "Parser.hpp"

class	Request;
class	Server;
class	Client;

typedef struct s_reqData
{
	int							answerCode;

	std::vector<std::string>	answerHeaders;
}	t_reqData;

typedef void (Request::*requestFnptr)();

class	Request
{
	private:
		Request();
		Request	&operator=(const Request &other);

		Server								*_server;
		Client								*_client;

		std::string							_pendingData;
		std::string							_type;
		requestFnptr						_requestFn;

		const t_location					*_validRequestLocation;

		std::string							_requestInBody;
		std::string							_requestOutBody;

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
		int									_requestAnswerCode;

		requestFnptr						getRequestFnptr(const std::string &name);

		void								RequestGET();
		std::string							GenerateAutoindexPage();

		void								RequestPOST();
		void								RequestDELETE();

		void								ParseRequest();
		void								GetRequestHeaders();
		void								ParseRequestStartLine(const std::string &input);
		void								CheckHostHeader(const std::string &input, const std::string &host, const std::string &listen);
		void								ParseContentLength(const std::string &input);
		void								ParseConnection(const std::string &input);
		void								ParseTransferEncoding(const std::string &input);
		void								ParseExpect(const std::string &input);
		void								GetValidMethod();
		bool								IsValidLocation(const t_location &location, std::string path);
		void								CheckAbilityToReadRequestBody();
		bool								IsBodyTooLarge(const size_t size);
		void								GetRequestInFileRealPath();
		void								GetRequestInFileRealPathDirectoryParsing(const std::string dirPath);
		bool								ShouldExecCGI(const std::string &path, const t_location &loc);

		std::string							GetRequestBody();
		void								ReadData(const size_t wantedBodyBytes);
		void								ReadData(const char c);
		std::string							GetTransferEncodingBodies();
		size_t								GetCurrentBodySize();
		void								CheckCRLF();

		void	CreateCGI(Server *server);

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

		void	SendSpecialRequest(const int code);

};

#endif
