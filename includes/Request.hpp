#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>
# include <unistd.h>

# include "Parser.hpp"

class	Request;
class	Server;
class	Client;

typedef struct s_reqData
{
	int		answerCode;

	std::vector<std::string>	answerHeaders;
}	t_reqData;

typedef void (Request::*requestFnptr)();

class	Request
{
	private:
		Server								*_server;
		Client								*_client;

		std::string							_pendingData;
		std::string							_type;
		requestFnptr						_requestFn;

		const t_location					*_validRequestLocation;

		std::string							_requestInBody;
		std::string							_requestOutBody;

		std::string							_requestOutContentType;
		std::map<std::string, std::string>	_requestOutSpecialHeaders;

		bool								_closeConnection;
		bool								_chunkedRequest;
		bool								_expect;
		bool								_autoindex;

		bool								_cgi;
		pid_t								_requestCgiPid;

		bool								_sendfile;
		std::string							_boundary;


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
		bool								CanExecMultipart();
		std::vector<std::string>			ExecuteMultipartBody();
		std::string							ParseBoundary(std::stringstream &ss);
		std::string							ParseBoundaryHeader(std::string data);
		void								RemoveBlankSpaces(std::string &data);
		void								CreateBoundaryFile(std::stringstream &ss, const std::string &filename);

		void								RequestDELETE();

		void								ParseRequest();
		void								GetRequestHeaders();
		void								ParseRequestStartLine(const std::string &input);
		std::pair<std::string, std::string>	ParseHeaderLine(const std::string &line, const std::string &requestType);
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
		void								CheckCleanRealPath(std::string &path);
		bool								ShouldExecCGI(const std::string &path, const t_location &loc);

		std::string							GetRequestBody();
		void								ReadData(const size_t wantedBodyBytes);
		void								ReadData(const char c);
		void								ReadData(const std::string &input);
		std::string							GetTransferEncodingBodies();
		size_t								GetCurrentBodySize();
		void								CheckCRLF();
		void								RemoveTransferEncodingTrailers();

		void								CreateCGI(Server *server);

		std::string 						GetFileType(const std::string &filepath);
		void								GetSpecialHeaders(std::string &body);
		void								ParseSpecialHeaders();
		std::string							BuildRequest(const int code, const std::string &body);
		void								BuildHeaders(const int code, std::string &request, const std::string &body);

	public:
		Request();
		Request(Client &client, Server &server);
		Request	&operator=(const Request &other);
		Request(const Request &other);
		~Request();

		Server				&getServer() const;
		Client				&getClient() const;
		const std::string	&getData() const;
		const std::string	&getType() const;
		bool				GetCreatedCgi() const;
		void				SetCreatedCgi(const bool value);
		pid_t				GetCgiPid() const;
		const std::string	&GetRequestInBody() const;
		void				SetRequestOutBody(const std::string &data);
		const requestFnptr	&getRequestFn() const;
		const t_location	&GetValidLocation() const;
		void				SetCloseConnection(const bool value);
		void				clearData();

		void				exec();

		void				SendRequest(const int code, std::string &body);
		void				SendRequest(const int code);
};

#endif
