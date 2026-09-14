#include "webserv.hpp"
#include "Server.hpp"

// nc 127.0.0.1 6969

int	main()
{
	Server	serv(0x7f000001, 6969);

	serv.Run();
	return (0);
}
