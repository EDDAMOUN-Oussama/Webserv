
#include "shared/CgiTypes.hpp"

CgiProcess::CgiProcess(): pid(-1), stdinFd(-1), stdoutFd(-1), writtenToChild(0), output(), stdinClosed(false), stdoutClosed(false) {}
