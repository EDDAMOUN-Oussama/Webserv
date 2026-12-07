#include "cgi/CgiHandler.hpp"

#include <poll.h>
#include <signal.h>
#include <sys/wait.h>

CgiResult::CgiResult() : success(false), timedOut(false), cancelled(false), exitCode(-1), rawOutput(), error(){}

CgiHandler::CgiHandler(): _manager(), _task(), _process(), _result(), _started(false),  _finished(false), _reaped(false), _waitStatusValid(false),  _stopping(false), _killSent(false),  _failed(false), _cancelled(false), _timedOut(false),  _startedAtMs(0), _stopStartedAtMs(0), _timeoutMs(0),  _killGraceMs(1000), _maxOutput(0), _waitStatus(0), _failureReason(){}

CgiHandler::~CgiHandler()
{
    if (_process.pid > 0)
/*this is the first of changed*/
    {
/*this is the end of changed*/
        _manager.signalChild(_process, SIGKILL);
/*this is the first of changed*/
        int status;
        while (waitpid(_process.pid, &status, 0) < 0 && errno == EINTR) {}
    }
/*this is the end of changed*/
    _manager.cleanup(_process);
}

bool CgiHandler::start(const CgiTask &task, unsigned long nowMs, unsigned long timeoutMs, std::size_t maxOutput, std::string &error)
{
    error.clear();
    if (_started)
    {
        error = "CgiHandler cannot be reused for another request";
        return (false);
    }
    if (timeoutMs == 0 || maxOutput == 0)
    {
        error = "CGI timeout and output limit must be positive";
        return (false);
    }

    _task = task; // Own the request body and environment until the child exits.
    if (!_manager.spawn(_task, _process, error))
        return (false);

    _startedAtMs = nowMs;
    _timeoutMs = timeoutMs;
    _maxOutput = maxOutput;
    _started = true;
    return (true);
}

void CgiHandler::requestStop(unsigned long nowMs, const std::string &reason)
{
    if (_stopping)
        return;

    _stopping = true;
    _stopStartedAtMs = nowMs;
    _failureReason = reason;
    _manager.closeStdin(_process);
    _manager.closeStdout(_process);
    if (_process.pid > 0)
        _manager.signalChild(_process, SIGTERM);
}

void CgiHandler::checkChild()
{
    if (_reaped || _process.pid <= 0)
        return;

    const CgiWaitStatus state = _manager.tryReap(_process, _waitStatus);
    if (state == CGI_WAIT_REAPED)
    {
        _reaped = true;
        _waitStatusValid = true;
    }
    else if (state == CGI_WAIT_ERROR)
    {
        _reaped = true;
        _failed = true;
        _failureReason = "Unable to reap CGI child";
    }
}

void CgiHandler::complete()
{
    if (_finished)
        return;

    _manager.cleanup(_process);
    _result.timedOut = _timedOut;
    _result.cancelled = _cancelled;
    if (_waitStatusValid && WIFEXITED(_waitStatus))
        _result.exitCode = WEXITSTATUS(_waitStatus);

    if (_timedOut)
        _result.error = "CGI execution timed out";
    else if (_cancelled)
        _result.error = "CGI request cancelled";
    else if (_failed)
        _result.error = _failureReason;
    else if (!_waitStatusValid || !WIFEXITED(_waitStatus) ||
             WEXITSTATUS(_waitStatus) != 0)
        _result.error = "CGI interpreter exited unsuccessfully";
    else
    {
        _result.success = true;
        _result.rawOutput.swap(_process.output);
    }

    _finished = true;
}

CgiHandleStatus CgiHandler::currentStatus() const
{
    if (!_started)
        return (CGI_HANDLE_IDLE);
    if (!_finished)
        return (CGI_HANDLE_RUNNING);
    if (_result.cancelled)
        return (CGI_HANDLE_CANCELLED);
    if (_result.success)
        return (CGI_HANDLE_SUCCESS);
    return (CGI_HANDLE_FAILED);
}

CgiHandleStatus CgiHandler::handleCGI(short stdinRevents, short stdoutRevents,
                                      unsigned long nowMs)
{
    if (!_started || _finished)
        return (currentStatus());

    if (!_stopping && nowMs - _startedAtMs >= _timeoutMs)
    {
        _timedOut = true;
        requestStop(nowMs, "CGI execution timed out");
    }

    if (!_stopping)
    {
        if (_process.stdinFd >= 0)
        {
            if ((stdinRevents & (POLLERR | POLLHUP | POLLNVAL)) != 0)
            {
                _failed = true;
                _failureReason = "CGI closed stdin before request body completed";
                _manager.closeStdin(_process);
            }
            else if ((stdinRevents & POLLOUT) != 0)
            {
                const CgiIoStatus state = _manager.onStdinWritable(_process, _task);
                if (state == CGI_IO_ERROR)
                {
                    _failed = true;
                    _failureReason = "CGI stdin write failed";
                }
            }
        }

        if (_process.stdoutFd >= 0)
        {
            if ((stdoutRevents & (POLLERR | POLLNVAL)) != 0)
            {
                _failed = true;
                _failureReason = "CGI stdout pipe error";
                _manager.closeStdout(_process);
            }
            else if ((stdoutRevents & (POLLIN | POLLHUP)) != 0)
            {
                const CgiIoStatus state =
                    _manager.onStdoutReadable(_process, _maxOutput);
                if (state == CGI_IO_ERROR)
                {
                    _failed = true;
                    _failureReason = "CGI output exceeded size limit";
                }
            }
        }

        if (_failed)
            requestStop(nowMs, _failureReason);
    }

/*this is the first of changed*/
    if (_process.stdinClosed)
        std::string().swap(_task.stdinBody);
/*this is the end of changed*/
    checkChild();

    if (!_stopping && _reaped && !_process.stdinClosed)
    {
        if (_process.writtenToChild < _task.stdinBody.size())
        {
            _failed = true;
            requestStop(nowMs, "CGI exited before receiving the request body");
        }
        else
            _manager.closeStdin(_process);
    }

    if (_stopping && !_reaped && !_killSent &&
        nowMs - _stopStartedAtMs >= _killGraceMs)
    {
        if (_process.pid > 0)
            _manager.signalChild(_process, SIGKILL);
        _killSent = true;
    }

    if (_reaped && (_stopping ||
        (_process.stdinClosed && _process.stdoutClosed)))
        complete();

    return (currentStatus());
}

void CgiHandler::cancel(unsigned long nowMs)
{
    if (!_started || _finished || _stopping)
        return;
    _cancelled = true;
    requestStop(nowMs, "CGI cancelled after client disconnect");
}

int CgiHandler::stdinFd() const
{
    return (_process.stdinFd);
}

int CgiHandler::stdoutFd() const
{
    return (_process.stdoutFd);
}

bool CgiHandler::isFinished() const
{
    return (_finished);
}

const CgiResult &CgiHandler::getResult() const
{
    return (_result);
}
