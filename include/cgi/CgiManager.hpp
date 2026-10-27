#ifndef WS_CGI_CGIMANAGER_HPP
#define WS_CGI_CGIMANAGER_HPP

// OUSSAMA owns process spawning and CGI output parsing.
// Redouane invokes spawn(), then registers returned pipe FDs in his EventLoop.
// Read/write callbacks must be invoked ONLY on poll-reported readiness.
// Hassan will convert CGI headers/body into a final HTTP response.

#include <string>
#include "shared/CgiTypes.hpp"

namespace ws {
class CgiManager {
public:
    bool spawn(const CgiTask &task, CgiProcess &process, std::string &error);
    void onStdinWritable(CgiProcess &process, const CgiTask &task);
    void onStdoutReadable(CgiProcess &process);
    void cleanup(CgiProcess &process);
};
} // namespace ws
#endif
