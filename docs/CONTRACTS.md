# Module contracts -- agree before implementing

## Data types
| Type | Produced by | Read by | Usage moment |
|---|---|---|---|
| `ServerConfig` | Oussama / `ConfigParser` | Redouane, Hassan | Startup and every request |
| `LocationConfig` | Oussama / `Router` | Hassan, Oussama CGI | After a request path is parsed |
| `HttpRequest` | Hassan / `HttpParser` | Hassan, Oussama | After all request headers/body were parsed |
| `HttpResponse` | Hassan / handler | Redouane | Before a response is sent |
| `CgiTask` | Hassan / handler | Oussama / CGI | If a request maps to a CGI route |
| `CgiProcess` | Oussama / CGI | Redouane / event loop | While CGI child and pipes are active |
| `RequestOutcome` | Hassan / handler | Redouane | Immediately after request dispatch |
| `ClientConnection` | Redouane | Redouane | Per connected client |

## Lifecycle
1. `main()` calls `ConfigParser::parseFile()`; if invalid, exit cleanly.
2. `Server::initialize()` creates nonblocking listening sockets for all endpoints.
3. `EventLoop::wait()` performs the single poll() call and returns readiness events.
4. Redouane uses `recv()` only when socket was reported readable.
5. Redouane calls Hassan's per-client `HttpParser::feed()` with received bytes.
6. Once parser returns `PARSE_COMPLETE`, Hassan resolves route via Oussama's `Router` and calls `HttpHandler::handle()`.
7. If outcome is `OUTCOME_RESPONSE`, Hassan serializes and Redouane queues bytes for `POLLOUT`.
8. If outcome is `OUTCOME_CGI`, Oussama starts CGI; Redouane registers CGI pipes in the SAME EventLoop.
9. When stdin pipe is writable, Oussama's callback sends request body; when stdout pipe readable, Oussama's callback collects CGI data. No blocking waits.
10. CGI output is parsed into an HTTP response by Hassan. Redouane queues and sends it.
11. On disconnect/timeout/error, Redouane coordinates cleanup with Oussama where CGI is active.

## Important decisions to finalize jointly
- HTTP framing: Content-Length, chunked and keep-alive behavior; no trust in a single recv.
- Header count/size and request-body limits; streaming large uploads vs buffering.
- Which layer owns server selection per listening port (Redouane) and longest URL route matching (Oussama).
- File root joins must avoid ../ traversal; reject unsafe paths.
- CGI stderr/exit status/timeout handling and nonblocking pipes.
- Response framing and status codes, especially CGI and bodyless responses.
- Ownership of `main.cpp`, `Makefile` and shared headers.

## Ownership / review protocol
- Only change a public field or signature after notifying BOTH other students.
- Use Pull Requests, never push directly to protected `main`.
- Merge small working slices and synchronize branches frequently.
- Build: `make`; contract tests: `./tests/test_contracts.sh`.

## Global-scope C++98 contracts

Use project-defined types directly, for example `ServerConfig` rather than `ws::ServerConfig`. The `std::` qualifier is retained.
