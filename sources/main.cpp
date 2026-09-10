#include "webserv.hpp"

#define BUFFER_SIZE 1024

// nc 127.0.0.1 6969

int	main()
{
	unsigned int		address = 0b01111111000000000000000000000001; //127.0.0.1
	unsigned short int	port = 6969;

	int	sock = socket(AF_INET, SOCK_STREAM, 0);
	if (-1 == sock)
	{
		std::cout << "socket() failed: "  << strerror(errno) << std::endl;
		return (1);
	}
	
	struct sockaddr_in sin = {
		.sin_family = AF_INET,
		.sin_port = htons(port),
		.sin_addr = {
			.s_addr = htonl(address)
		}
	};
	
	if (0 != bind(sock, (struct sockaddr *)&sin, sizeof(sin)))
	{
		std::cout << "bin() failed: "  << strerror(errno) << std::endl;
		return (1);
	}

	// int	enable = 1;
	// if (0 != setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
	// {
	// 	std::cout << strerror(errno) << std::endl;
	// 	return (1);
	// }

	if (0 != listen(sock, 2))
	{
		std::cout << "listen() failed: " << strerror(errno) << std::endl;
		return (1);
	}

	int	new_sock = accept(sock, NULL, NULL);
	if (-1 == new_sock)
	{
		std::cout << "accept() failed: "  << strerror(errno) << std::endl;
		return (1);
	}

	char	buf[BUFFER_SIZE];
	while (true)
	{
		std::memset(buf, 0, sizeof(buf));
		if (-1 == read(new_sock, buf, BUFFER_SIZE))
			break;
		std::cout << buf;
	}
	std::cout << std::endl;
	return (0);
}
