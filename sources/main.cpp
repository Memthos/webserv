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
	std::cout << "Successfully created socket: " << sock << std::endl;
	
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
	std::cout << "Successfully bound socket: " << sock << std::endl;

	// int	enable = 1;
	// if (0 != setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
	// {
	// 	std::cout << strerror(errno) << std::endl;
	// 	return (1);
	// }

	if (0 != listen(sock, 1))
	{
		std::cout << "listen() failed: " << strerror(errno) << std::endl;
		return (1);
	}

	while (true)
	{
		int	new_sock = accept(sock, NULL, NULL);
		if (-1 == new_sock)
		{
			std::cout << "accept() failed: "  << strerror(errno) << std::endl;
			return (1);
		}
		std::cout << "Successfully accepted socket: " << sock << " to: " << new_sock << std::endl;

		char	buf[BUFFER_SIZE];
		while (true)
		{
			std::memset(buf, 0, sizeof(buf));
			if (read(new_sock, buf, BUFFER_SIZE) < 1)
				break;
			std::cout << buf;
			if (0 == std::strcmp(buf, "exit\n"))
			{
				close(new_sock);
				close(sock);
				return (0);
			}
		}
		close(new_sock);
	}
	close(sock);
	std::cout << std::endl;
	return (0);
}
