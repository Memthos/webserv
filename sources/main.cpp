#include "webserv.hpp"
#include "Server.hpp"

// nc -N 127.0.0.1 6969
// then: ctrl+@ and ctrl+a-z for a packet size of 1 to 26 characters

int	main()
{
	Server	serv(0x7f000001, 6969);

	serv.Run();
	return (0);
}
