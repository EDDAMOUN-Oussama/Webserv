*This project has been created as part of the 42 curriculum by OUSSAMA_LOGIN, REDOUANE_LOGIN, HASSAN_LOGIN.*

# Webserv

## Description
A C++98 HTTP server built as a team project by **Oussama**, **Redouane** and **Hassan**.
This repository starts with a **scaffold and shared interfaces**, not an implemented server.

## Ownership
- Oussama: configuration parsing, routing, CGI (`feat/config-cgi`).
- Redouane: sockets, nonblocking event loop, connection lifecycle (`feat/core`).
- Hassan: HTTP request parser, response writer, handlers and files (`feat/http`).
See [responsibilities](docs/OWNERSHIP.md) and [contracts](docs/CONTRACTS.md).

## Instructions
```sh
make
./tests/test_contracts.sh
./webserv config/default.conf
```
The final command **intentionally fails** at this stage, showing a TODO from ConfigParser.
Start the live server only after implementing configuration, core and HTTP.
Use `make clean`, `make fclean` and `make re` as needed.

## Resources
- Project subject: Webserv version 24.1 (provided by 42).
- RFC 9110 / 9112: HTTP Semantics / HTTP/1.1.
- RFC 3875: Common Gateway Interface (CGI/1.1).
- `man 2 poll`, `man 2 socket`, `man 2 execve`, `man 2 pipe`.

AI assistance disclosure: AI was used to discuss the modular architecture, create this
initial scaffold and document interface contracts. All implementation, tests and
claims must be reviewed, understood, adapted and validated by the students.

**Before submission:** replace OUSSAMA_LOGIN, REDOUANE_LOGIN, HASSAN_LOGIN with
actual 42 intra logins; keep this README in English as required by the subject.

## Project namespace convention

This project does not declare custom or anonymous C++ namespaces. All project-defined types (for example, `ServerConfig`, `HttpRequest`, `CgiTask`, `RequestOutcome`) are in global scope. Keep `std::` for C++ standard library symbols.
