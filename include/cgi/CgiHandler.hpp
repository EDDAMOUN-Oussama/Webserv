#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include <cstddef>
#include <string>
#include "cgi/CgiManager.hpp"

enum CgiHandleStatus
{
    CGI_HANDLE_IDLE,
    CGI_HANDLE_RUNNING,
    CGI_HANDLE_SUCCESS,
    CGI_HANDLE_FAILED,
    CGI_HANDLE_CANCELLED
};

class CgiResult
{
    public:
        bool success;
        bool timedOut;
        bool cancelled;
        int exitCode;
        std::string rawOutput;
        std::string error;

        CgiResult();
};

// One CgiHandler instance owns exactly one CGI job. Do not copy it.
// The EventLoop must retain it until handleCGI() returns a terminal status.
class CgiHandler
{
    private:
        CgiManager _manager;
        CgiTask _task;
        CgiProcess _process;
        CgiResult _result;

        bool _started;
        bool _finished;
        bool _reaped;
        bool _waitStatusValid;
        bool _stopping;
        bool _killSent;
        bool _failed;
        bool _cancelled;
        bool _timedOut;

        unsigned long _startedAtMs;
        unsigned long _stopStartedAtMs;
        unsigned long _timeoutMs;
        unsigned long _killGraceMs;
        std::size_t _maxOutput;
        int _waitStatus;
        std::string _failureReason;

        CgiHandler(const CgiHandler &);
        CgiHandler &operator=(const CgiHandler &);

        void requestStop(unsigned long nowMs, const std::string &reason);
        void checkChild();
        void complete();
        CgiHandleStatus currentStatus() const;

    public:
        CgiHandler();
        ~CgiHandler();

        bool start(const CgiTask &task, unsigned long nowMs,
                   unsigned long timeoutMs, std::size_t maxOutput,
                   std::string &error);

        // Call ONLY after the shared EventLoop has called its ONE poll().
        // Pass revents for this job's current stdinFd and stdoutFd, or 0.
        CgiHandleStatus handleCGI(short stdinRevents, short stdoutRevents,
                                  unsigned long nowMs);
        void cancel(unsigned long nowMs);

        int stdinFd() const;
        int stdoutFd() const;
        bool isFinished() const;
        const CgiResult &getResult() const;
};

#endif
