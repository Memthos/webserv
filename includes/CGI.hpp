#ifndef CGI_HPP
# define CGI_HPP

# include <ctime>
# include <string>

class	Server;

class	CGI
{
	private:
		int		_pid;
		int		_exit_status;
		int		_inputfd;
		int		_outputfd;
		bool	_input_available;
		bool	_output_available;
		bool	_exited;
		bool	_timed_out;
		bool	_isExecuting;
		bool	_finishedRequest;
		time_t	_timeout;
		time_t	_startTime;
		Server	*_server;
	public:
		CGI();
		CGI(Server &serv, time_t timeout);
		CGI(const CGI &other);
		CGI	&operator=(const CGI &other);
		~CGI();

		int				getPid() const;
		int				getExitStatus() const;
		int				getInputfd() const;
		int				getOutputfd() const;
		bool			getInputAvailability() const;
		void			setInputAvailability(bool state);
		bool			getOutputAvailability() const;
		void			setOutputAvailability(bool state);
		bool			getStateExited() const;
		void			setStateExited(bool state);
		bool			getStateTimedOut() const;
		void			setStateTimedOut(bool state);
		bool			getFinishedRequest() const;
		void			setFinishedRequest(bool state);
		bool			getIsExecuting() const;
		void			setIsExecuting(bool state);
		const Server	&getServer() const;
		time_t			getStartTime() const;
		time_t			getTimeout() const;

		void	update();
		bool	receiveData(std::string &data);
		bool	sendData(const std::string &data);
		void	exec(char * const *cgiArgs, char * const *cgiEnvp);
		void	checkProcess();
};

std::ostream	&operator<<(std::ostream &os, const CGI &cgi);

#endif
