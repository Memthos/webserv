#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>

# include "Parser.hpp"
# include "Client.hpp"

class	Request;
class	Server;

typedef void (Request::*requestFnptr)(const Client*, Server*, const std::string &);

class	Request
{
	private:
		Request();

		Server				*_server;
		const Client		*_client;
		std::string			_data;
		std::string			_type;
		requestFnptr		_requestFn;
		const t_location	*_validLocation;

		requestFnptr				getRequestFnptr(const std::string &name);

		std::string					BuildRequest(const std::string &body, const std::string &contentType, const int retCode);
		void						BuildErrorRequestBody(const int code);
		void						AddAdditionalHeaderFlags(std::string &header, const int code);

		std::string					GetFileData(const std::string &filepath);
		std::string					GetReqAskedPath(const std::string &reqType, const std::string &input);

		bool						IsValidLocation(const t_location &location, std::string path);
		void						IsMethodAllowed(const t_location &loc, const std::string &method);
		bool						IsBodyTooLarge(const std::string &contLen, Server *server, const t_location &loc);

		std::pair<std::string, int>	GetReqCompleteFilepath(const t_config &serverConf, const t_location &loc, const std::string reqAskedPath);
		std::string 				GetReqContentType(const std::string &filepath);
		std::string					GetContentLength(const std::string &str);

	public:
		Request(const Client &client, Server &server, const std::string &type);
		Request(const Request &other);
		Request &operator=(const Request &other);
		~Request();

		Server				&getServer() const;
		const Client		&getClient() const;
		const std::string	&getData() const;
		const std::string	&getType() const;
		const requestFnptr	&getRequestFn() const;
		const t_location	&getvalidLocation() const;

		void	exec();

		void	Get(const Client *client, Server *server, const std::string &data);
		void	Post(const Client *client, Server *server, const std::string &data);
		void	Delete(const Client *client, Server *server, const std::string &data);

		class NullRequestPtrException : public std::exception
		{
			const char *what() const throw();
		};
};

#endif
