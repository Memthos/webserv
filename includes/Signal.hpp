#ifndef SIGNAL_HPP
# define SIGNAL_HPP

# include <signal.h>

class Signal
{
	private:
		int	_signal;
	public:
		Signal();
		Signal(int sig, sighandler_t handler);
		Signal(const Signal &other);
		Signal	&operator=(const Signal &other);
		~Signal();

		static void	sigHandler(int sig);
};

#endif
