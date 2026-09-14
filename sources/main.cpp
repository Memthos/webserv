#include "webserv.hpp"

#define BUFFER_SIZE 1024

// nc 127.0.0.1 6969

int	main()
{
	int				status;
	char			buf[1024] = {0};
	struct pollfd	fds[1];

	fds[0].fd = 0;
	fds[0].events = POLLIN;
	for (size_t i = 0; i < 3; ++i)
	{
		status = poll(fds, 1, 3000);
		if (-1 == status)
		{
			std::cout << strerror(errno) << std::endl;
			continue;
		}
		if (0 == status)
		{
			std::cout << "Timed out" << std::endl;
			continue;
		}
		if (fds[0].revents & POLLIN)
		{
			read(fds[0].fd, buf, 1024);
			std::cout << "buf: " << buf << std::endl;
		}
		std::cout << "socket() failed: "  << strerror(errno) << std::endl;
		return (1);
	}
	return (0);

	// unsigned int		address = 0x7f000001; //127.0.0.1
	// unsigned short int	port = 6969;

	// int	server_socket = socket(AF_INET, SOCK_STREAM, 0);
	// if (-1 == server_socket)
	// {
	// 	std::cout << "socket() failed: "  << strerror(errno) << std::endl;
	// 	return (1);
	// }
	// std::cout << "Successfully created socket: " << server_socket << std::endl;
	
	// struct sockaddr_in sin = {
	// 	.sin_family = AF_INET,
	// 	.sin_port = htons(port),
	// 	.sin_addr = {
	// 		.s_addr = htonl(address)
	// 	}
	// };
	
	// if (0 != bind(server_socket, (struct sockaddr *)&sin, sizeof(sin)))
	// {
	// 	std::cout << "bin() failed: "  << strerror(errno) << std::endl;
	// 	return (1);
	// }
	// std::cout << "Successfully bound socket: " << server_socket << std::endl;

	// // int	enable = 1;
	// // if (0 != setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)))
	// // {
	// // 	std::cout << strerror(errno) << std::endl;
	// // 	return (1);
	// // }

	// if (0 != listen(server_socket, 1))
	// {
	// 	std::cout << "listen() failed: " << strerror(errno) << std::endl;
	// 	return (1);
	// }

	// while (true)
	// {
	// 	int	client_socket = accept(server_socket, NULL, NULL);
	// 	if (-1 == client_socket)
	// 	{
	// 		std::cout << "accept() failed: "  << strerror(errno) << std::endl;
	// 		return (1);
	// 	}
	// 	std::cout << "Successfully accepted socket: " << client_socket << " from: " << server_socket << std::endl;

	// while (true)
	// {
	// 	int	client_socket = accept(server_socket, NULL, NULL);
	// 	if (-1 == client_socket)
	// 	{
	// 		std::cout << "accept() failed: "  << strerror(errno) << std::endl;
	// 		return (1);
	// 	}
	// 	std::cout << "Successfully accepted socket: " << server_socket << " to: " << client_socket << std::endl;

	// 	std::string	line;
	// 	while (true)
	// 	{
	// 		std::getline(std::cin, line);
	// 		std::cout << line;
	// 		if (line == "exit")
	// 		{
	// 			close(client_socket);
	// 			close(server_socket);
	// 			return (0);
	// 		}
	// 	}
	// 	close(client_socket);
	// }
	// close(server_socket);
	// std::cout << std::endl;
	return (0);
}
