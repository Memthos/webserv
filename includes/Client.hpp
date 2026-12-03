#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>

# include "IDevice.hpp"
# include "Request.hpp"

typedef enum e_client_status
{
	CLIENT_CONNECTED,
	CLIENT_DISCONNECTED,
}	client_status;

class Client : public IDevice
{
	private:
		client_status	_status;
		Request			_request;
		std::string		_pendingData;
		time_t			_timeout;
		time_t			_startTime;
	public:
		Client();
		Client(int sock, sockaddr_in sin, time_t timeout = 60);
		Client(const Client &other);
		Client	&operator=(const Client &other);
		~Client();

		uint32_t		getAddress() const;
		uint16_t		getPort() const;
		int				getSocket() const;
		sockaddr_in		getSin() const;
		time_t			getStartTime() const;
		void			resetStartTime();
		time_t			getTimeout() const;
		client_status	getStatus() const;
		void			setStatus(client_status status);
		const Request	&getRequest() const;
		Request			&getRequest();
		void			setRequest(Request &req);

		const std::string	&getData() const;
		void				addData(const std::string &data);
		void				clearData();
};

std::ostream	&operator<<(std::ostream &os, const Client &client);

#endif
