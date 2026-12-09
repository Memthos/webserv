#ifndef CGI_HPP
# define CGI_HPP

# include <ctime>
# include <string>
# include <vector>

class	Server;

class	CGI
{
	private:
		std::string	_pendingData;
		int			_pid;
		int			_exit_status;
		int			_inputfd;
		int			_outputfd;
		bool		_input_available;
		bool		_output_available;
		bool		_exited;
		bool		_timed_out;
		bool		_isExecuting;
		bool		_failure;
		time_t		_timeout;
		time_t		_startTime;
		std::vector<char *>	_args;
		std::vector<char *>	_envp;
		Server		*_server;

		void	exec();

	public:
		CGI();
		CGI(Server &serv, time_t timeout, std::vector<char *> &cgiArgs, std::vector<char *> &cgiEnvp);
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
		bool			getIsExecuting() const;
		void			setIsExecuting(bool state);
		bool			getFailure() const;
		void			setFailure(bool state);
		const Server	&getServer() const;
		time_t			getStartTime() const;
		time_t			getTimeout() const;
		const std::string	&getPendingData() const;

		void				update();
		void				checkProcess();
		bool				receiveData(std::string &data);
		bool				sendData(const std::string &data);
};

std::ostream	&operator<<(std::ostream &os, const CGI &cgi);

#endif
