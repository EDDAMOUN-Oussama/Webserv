
#ifndef REQUESTOUTCOME_HPP
#define REQUESTOUTCOME_HPP

#include "../http/httpResponse.hpp"
#include "shared/CgiTypes.hpp"

/*
** SHARED CONTRACT: REQUEST OUTCOME
**
** OWNER: Hassan (HTTP Request Handling)
**
** HASSAN (HTTP):
** - Creates a RequestOutcome after handling an HTTP request.
** - Sets OUTCOME_RESPONSE for an immediate HTTP response.
** - Sets OUTCOME_CGI when CGI execution is required.
** - Fills HttpResponse or CgiTask according to the outcome.
**
** REDOUANE (CORE):
** - Receives RequestOutcome from Hassan's HttpHandler.
** - For OUTCOME_RESPONSE, queues HttpResponse for sending.
** - For OUTCOME_CGI, coordinates asynchronous CGI execution.
** - Registers CGI pipes in the single EventLoop.
**
** OUSSAMA (CGI):
** - Receives CgiTask when the outcome is OUTCOME_CGI.
** - Starts and manages CGI execution using CgiManager.
** - Provides CGI output for HTTP response construction.
**
** IMPORTANT:
** - CGI execution must not block the server.
** - Never call a blocking wait for CGI completion.
** - CGI pipe I/O must follow EventLoop readiness.
** - Only the field matching kind contains meaningful output.
** - Changes to this shared contract require team review.
*/

enum OutcomeKind
{
    OUTCOME_RESPONSE,
    OUTCOME_CGI
};

class RequestOutcome
{
    public:
        OutcomeKind kind;
        Httpresponse response;
        CgiTask cgiTask;

        RequestOutcome();
};

#endif
