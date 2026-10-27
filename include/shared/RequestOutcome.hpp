#ifndef WS_SHARED_REQUESTOUTCOME_HPP
#define WS_SHARED_REQUESTOUTCOME_HPP

// SHARED CONTRACT -- Hassan returns this to Redouane.
// An HTTP request either has an immediate response or requires an async CGI task.
// Oussama owns CGI execution; no one should block waiting for CGI here.

#include "shared/HttpTypes.hpp"
#include "shared/CgiTypes.hpp"

namespace ws {

enum OutcomeKind {
    OUTCOME_RESPONSE,
    OUTCOME_CGI
};

struct RequestOutcome {
    OutcomeKind kind;
    HttpResponse response;
    CgiTask cgiTask;

    RequestOutcome() : kind(OUTCOME_RESPONSE) {}
};

} // namespace ws
#endif
