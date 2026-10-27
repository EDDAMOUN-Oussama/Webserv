# Test plan

## Scaffold checks (available immediately)
- `make` -- builds with `-Wall -Wextra -Werror -std=c++98`.
- `./tests/test_contracts.sh` -- asserts route selection, basic response formatting, event loop registration, common contracts.
- `./webserv` -- currently exits with explicit TODO error; expected until ConfigParser is implemented.

## Mandatory tests to add during implementation
- Oussama: valid/invalid syntax, duplicate listeners, method lists, longest URL matching, CGI POST env/EOF, unexpected child death, CGI timeout.
- Redouane: concurrent clients, slow reader/writer, partial send/recv, peer disconnect, several ports, socket/pipe nonblocking poll readiness, high-load stability.
- Hassan: incomplete request-line/headers/body, chunked input, invalid header, body size exceeded, GET/index/autoindex, upload, DELETE, redirects, 404/405/413/500.
- Together: browser tests, curl tests, CGI concurrent with static traffic, compare appropriate behavior with NGINX.
