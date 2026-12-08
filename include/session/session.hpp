#ifndef SESSION_HPP
#define SESSION_HPP

#include <map>
#include <string>
#include <fstream>
#include "../http/httpRequest.hpp"
#include "../http/httpResponse.hpp"

std::map<std::string, std::string> ParseCookies(const std::string &header);


struct Session
{
    std::map<std::string, std::string> data;
    time_t expires;
};

class SessionManager
{
private:
    std::map<std::string, Session> _sessions;
    int _ttl;
    static std::string GenerateId();

public:
    SessionManager(int ttl = 3600);
    std::string Create();
    Session *Get(const std::string &id);
    void Destroy(const std::string &id);
    void Cleanup();
};
Session *SessionFromRequest(const HttpRequest &req, SessionManager &mgr, std::string &sid);
void SetSessionCookie(Httpresponse &res, const std::string &sid, int maxAge);
Httpresponse HandleLogin(const HttpRequest &req, SessionManager &sessions);
Httpresponse HandleLogout(const HttpRequest &req, SessionManager &sessions);
Httpresponse HandleProfile(const HttpRequest &req, SessionManager &sessions, ServerConfig &serv);
#endif