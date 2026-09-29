#ifndef SIGNAL_HPP
# define SIGNAL_HPP

# include <iostream>
# include <cstring>
# include <csignal>
# include <cerrno>

# include "Server.hpp"

class Signal
{
	private:
		int				_signal;
	public:
		Signal();
		Signal(int sig);
		Signal(const Signal &other);
		Signal	&operator=(const Signal &other);
		~Signal();

		static void	sigHandler(int sig);
};

#endif
