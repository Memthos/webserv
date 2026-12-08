*This project has been created as part of the 42 curriculum by mperrine, juperrin*

## Description

**webserv** is an HTTP server written in **C++98**, built from scratch as part of the 42 curriculum. The goal is to understand how the web works under the hood: how a server accepts connections, parses HTTP requests, and builds responses that standard web browsers can understand.

The server is configured through a file inspired by the `server` section of NGINX, is designed to remain **non-blocking and available at all times**  and respect the HTTP/1.1 norm.

### Features

- **Single-loop I/O multiplexing**: a single `poll()` monitors all sockets (listening and client sockets) for reading and writing simultaneously. No read or write is ever performed without going through it.
- **Multiple ports and interfaces**: the server can listen on several `interface:port` pairs to serve different websites.
- **HTTP methods**: `GET`, `POST` and `DELETE`.
- **Static website hosting**: serves fully static content with accurate HTTP status codes.
- **File uploads**: clients can upload files to a configurable location on the server.
- **CGI support**: executes scripts in php, with the proper environment variables and working directory
- **Chunked request**: handling of chunked requests (un-chunked before being passed to the request handler).
- **Default and custom error pages**: built-in error pages are provided when none are configured.
- **Robustness**: client disconnections are handled properly, requests never hang indefinitely, and the server is designed to withstand stress tests.

### Configuration file

The configuration file lets you define, per server and per route:

- the `interface:port` pairs to listen on;
- default error pages;
- the maximum allowed size of client request bodies;
- the list of accepted HTTP methods for a route;
- HTTP redirections;
- the root directory from which files are served (e.g. `/kapouet` rooted to `/tmp/www`);
- enabling or disabling directory listing;
- the default file served when the requested resource is a directory;
- whether or not uploads are allowed;
- CGI executable location.

## Instructions

To build the project:

```sh
make
```

To run the project:

```sh
./webserv [configuration file]
```

To remove object and executable files:

```sh
make fclean
```

## Resources

[HTTP 1.1 RFC](https://datatracker.ietf.org/doc/html/rfc9110)

[Mozilla HTTP guides](https://developer.mozilla.org/en-US/docs/Web/HTTP)

[TCP programming](https://bousk.developpez.com/cours/reseau-c++/TCP/01-premiers-pas/)

[Socket programming](https://www.geeksforgeeks.org/cpp/socket-programming-in-cpp/)

[Webserv condensed guide](https://hackmd.io/@laian/SJZHcOsmT)

AI was used to make the website used in the corrections
