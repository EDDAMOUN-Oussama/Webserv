# Responsibilities and file ownership

## Oussama -- Config + CGI (feat/config-cgi)
- Owns: `include/config/`, `src/config/`, `include/cgi/`, `src/cgi/`, `config/`.
- Inputs: config filename; request CGI task; normalized URL path / server config.
- Outputs: `std::vector<ServerConfig>`, `const LocationConfig *`, `CgiProcess` + CGI output.
- When used: config parser at startup; router per HTTP request; CGI only for CGI route.
- Mandatory: config validation, multiple endpoints, route rules, one CGI, env and pipes.
- Bonus: additional CGI interpreter(s).

## Redouane -- Core (feat/core)
- Owns: `include/core/`, `src/core/`, `src/main.cpp`, initial `Makefile`.
- Inputs: `ServerConfig` list, bytes from clients, `RequestOutcome`, ready CGI pipe FDs.
- Outputs: accepted clients, readable buffers, async pipe events, bytes sent to clients.
- When used: lifetime of server; one poll loop for ALL waiting socket/pipe I/O.
- Mandatory: non-blocking listeners/clients/pipes, partial IO, multiple ports, timeouts.
- Bonus support: CGI / session end-to-end stability and stress tests.

## Hassan -- HTTP (feat/http)
- Owns: `include/http/`, `src/http/`, static/upload handlers, HTTP-focused tests.
- Inputs: bytes, limits, parsed config + location, CGI stdout after completion.
- Outputs: `HttpRequest`, `HttpResponse`, `RequestOutcome`.
- When used: parser for every connection; handler for every finished request.
- Mandatory: GET, POST, DELETE; static, upload, index, autoindex, redirects, errors.
- Bonus: Cookies and sessions.

## All three -- shared contracts
- Own together: `include/shared/`, `docs/CONTRACTS.md`, `tests/integration/`.
- Never edit shared contracts in isolation; discuss and review any change.
- No direct edits to `main` after setup; use Pull Requests with build/tests.
- The scaffold only compiles and tests initial contracts; it is NOT a completed server.
