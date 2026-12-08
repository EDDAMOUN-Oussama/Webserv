*This project has been created as part of the 42 curriculum by <oeddamou>, <haboucha>, <rmouafik>.*

# Webserv

## Description

Webserv is an HTTP/1.1 web server written in C++98, built from scratch as part of the 42 curriculum. The goal of the project is to understand how a web server works internally: sockets, non-blocking I/O, the HTTP protocol, configuration files and CGI.

The server is configured through an NGINX-inspired configuration file and runs as a single process with a single `poll()` loop. No thread is used, and no read or write on a socket or a CGI pipe happens without `poll()` reporting readiness first.

### Features

- HTTP/1.1 request parsing: request line, headers, `Content-Length` bodies and `Transfer-Encoding: chunked` bodies.
- Methods: `GET`, `POST`, `DELETE`.
- Static file serving with MIME types, default index files, automatic directory listing (autoindex) and HTTP redirections.
- Custom error pages and correct status codes (400, 403, 404, 405, 411, 413, 414, 431, 500, 501, 502, 504, ...).
- File upload with `POST` into a configurable upload directory.
- Several servers (`host:port`) in a single process, one listening socket for each.
- Limit on the client request body size (`client_max_body_size`), globally or per location.
- CGI execution (for example Python and PHP) with the request body sent to the script's standard input, the CGI environment variables set, and the script output converted into an HTTP response.
- Robustness: partial reads and writes, idle client timeouts, CGI timeout and cleanup, `SIGPIPE` ignored, no leaked file descriptors or zombie processes.

### Architecture

The work is split into three parts, each with its own directory:

| Part | Directory | Responsibility |
|---|---|---|
| Core | `src/core`, `include/core` | Listening sockets, the `poll()` event loop, `Client` state (input and output buffers, timeouts), CGI pipes in the event loop |
| HTTP | `src/http`, `include/http` | Request parser, routing to locations, response building (static files, uploads, delete, errors, CGI output conversion) |
| Config and CGI | `src/config`, `src/cgi`, `include/config`, `include/cgi` | Configuration parser, CGI task building (environment, paths), process creation (`fork`, `pipe`, `dup2`, `execve`), CGI lifecycle |

Shared types are in `include/shared`.

How a request flows through the server:

1. The core accepts the connection and sets the socket non-blocking. The client is added to the `poll()` list.
2. When the socket is readable, the core reads one chunk into the client buffer and asks the parser whether the request is complete.
3. The matching `server` block is chosen from the listening socket the client connected to.
4. If the request targets a CGI script, a CGI job is started and its pipes are added to the same `poll()` list. When the script finishes, its output is converted into a response. Otherwise, the HTTP layer builds the response directly.
5. The response is stored in the client output buffer, and the core sends it in several steps whenever the socket is writable.
6. The connection is closed once the response is sent (`Connection: close`).

## Instructions

### Requirements

- A Linux or macOS system with a C++ compiler supporting `-std=c++98`.
- `make`.
- Optional, for CGI tests: `python3` and `php-cgi`.

### Build

```sh
make          # build the webserv executable
make clean    # remove object files
make fclean   # remove object files and the executable
make re       # rebuild from scratch
```

The project is compiled with `-Wall -Wextra -Werror -std=c++98`.

### Run

```sh
./webserv [configuration_file]
```

For example:

```sh
./webserv config/default.conf
./webserv config/multi-server.conf
```

Run the server from the project root, because relative paths in the configuration (`root`, `upload_store`, `error_page`, `cgi`) are resolved from the current directory.

### Configuration file

Example:

```
server {
    listen 127.0.0.1:8080;
    client_max_body_size 1G;
    error_page 404 ./www/errors/404.html;

    location / {
        root ./www;
        index form.html;
        methods GET POST;
        upload_store ./www/upload;
    }

    location /upload {
        root ./www/upload;
        methods GET POST DELETE;
        upload_store ./www/upload;
        autoindex on;
    }

    location /cgi/ {
        root ./www/cgi;
        methods GET POST;
        cgi .py /usr/bin/python3;
        cgi .php /usr/bin/php-cgi;
    }

    location /post_body {
        client_max_body_size 100;
        root ./www/tester/post_body;
        methods POST;
    }
}
```

Main directives:

| Directive | Context | Meaning |
|---|---|---|
| `listen host:port;` | server | Address and port to listen on. Two servers cannot share the same `host:port` |
| `client_max_body_size n;` | server, location | Maximum request body size in bytes. Above it, the answer is `413` |
| `error_page code path;` | server | Custom page for an error status code |
| `location /prefix { ... }` | server | Rules for the URLs beginning with the prefix |
| `root path;` | location | Directory the location is served from. The location prefix is removed from the URL |
| `index file;` | location | Default file for a directory |
| `methods GET POST DELETE;` | location | Allowed methods. Others get `405` |
| `autoindex on;` | location | Directory listing when no index file exists |
| `upload_store path;` | location | Directory where `POST` uploads are saved |
| `cgi .ext /path/to/interpreter;` | location | Interpreter used for files with this extension |

### Manual simple tests

```sh
# Static files
curl -i http://127.0.0.1:8080/

# Upload, download and delete
curl -i -X POST --data "hello" http://127.0.0.1:8080/upload/a.txt
curl -i http://127.0.0.1:8080/upload/a.txt
curl -i -X DELETE http://127.0.0.1:8080/upload/a.txt

# CGI
curl -i "http://127.0.0.1:8080/cgi/hello.py?name=test"
curl -i -X POST --data "body" http://127.0.0.1:8080/cgi/echo.py

```

The page `www/form.html` provides a browser interface to upload files, list and delete them, and run the CGI scripts.

The official 42 `tester` can be run against the server with the `cgi_tester` binary configured as the interpreter of `.bla` files.

### Known limitations

- Connections are closed after each response (`Connection: close`). There is no keep-alive.
- `Range` requests are not supported, so videos play from the beginning and seeking is limited.
- Static files and uploads are loaded in memory, so very large files use a lot of RAM.
- Only IPv4 is supported.

## Resources

### References

- RFC 9110, HTTP Semantics: https://www.rfc-editor.org/rfc/rfc9110
- RFC 9112, HTTP/1.1: https://www.rfc-editor.org/rfc/rfc9112
- RFC 3875, The Common Gateway Interface (CGI) Version 1.1: https://www.rfc-editor.org/rfc/rfc3875
- Beej's Guide to Network Programming: https://beej.us/guide/bgnet/
- NGINX documentation, used as the reference behavior: https://nginx.org/en/docs/
- Manual pages: `socket(2)`, `bind(2)`, `listen(2)`, `accept(2)`, `poll(2)`, `fcntl(2)`, `recv(2)`, `send(2)`, `pipe(2)`, `fork(2)`, `execve(2)`, `waitpid(2)`

### Use of AI

An AI assistant (Claude) was used as a learning aid during the development of the core part of the project:

- explaining the concepts (sockets, non-blocking I/O, `poll()`, `POLLIN`/`POLLOUT`,

- suggesting test commands and the test page `www/form.html`;

All the AI suggestions were read, understood, tested and adapted by the team members, who are able to explain every part of the code.