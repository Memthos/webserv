#ifndef TYPES_HPP
# define TYPES_HPP

# define INVALID_SOCKET -1
# define INVALID_PID -1
# define BUFFER_SIZE 4096

typedef unsigned int		uint32;
typedef unsigned short int	uint16;
typedef unsigned char		uint8;

typedef enum e_exit_status
{
	SUCCESS,
	FAILURE,
}	status;

typedef enum e_server_status
{
	SERV_HEALTHY,
	SERV_START_FAIL,
	SERV_STOP_REQ,
}	server_status;

#endif
