#include <cstring>
#include <csignal>
#include <iostream>

#include "Signal.hpp"
#include "Manager.hpp"

Signal::Signal()
{
	_signal = 0;
	return ;
}

Signal::Signal(int sig, sighandler_t handler)
{
	_signal = sig;
	if (SIG_ERR == signal(_signal, handler))
		std::cerr << "Signal: failed to set signal " << _signal << ": " << strerror(errno) << std::endl;
	return ;
}

Signal::Signal(const Signal &other)
{
	if (this != &other)
	{
		_signal = other._signal;
	}
	return ;
}

Signal	&Signal::operator=(const Signal &other)
{
	if (this != &other)
	{
		_signal = other._signal;
	}
	return (*this);
}

Signal::~Signal() {}

void	Signal::sigHandler(int sig)
{
	switch (sig)
	{
		case SIGINT:
		case SIGQUIT:
		case SIGTERM:
			Manager::stopRequested = true;
			break;
		case SIGPIPE:
			break;
		default:
			break;
	}
	return ;
}
