
#ifndef REQUESTOUTCOME_HPP
#define REQUESTOUTCOME_HPP

#include "../http/httpResponse.hpp"
#include "shared/CgiTypes.hpp"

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
