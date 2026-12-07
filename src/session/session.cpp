#include "../../include/session/session.hpp"
#include "../../include/http/httpResponse.hpp"
#include "../../include/http/httpResponse.hpp"


std::map<std::string, std::string> ParseCookies(const std::string &header)
{
    std::map<std::string, std::string> cookies;
    size_t pos = 0;

    while (pos < header.size())
    {
        size_t end = header.find(';', pos);
        if (end == std::string::npos)
            end = header.size();

        std::string pair = header.substr(pos, end - pos);   // "SID=abc123"
        size_t eq = pair.find('=');
        if (eq != std::string::npos)
        {
            std::string key = pair.substr(0, eq);
            std::string val = pair.substr(eq + 1);
            size_t s = key.find_first_not_of(" \t");        // 7yed l-espaces
            if (s != std::string::npos)
                key = key.substr(s);
            cookies[key] = val;
        }
        pos = end + 1;
    }
    return cookies;
}

SessionManager::SessionManager(int ttl) : _ttl(ttl) {}

std::string ToLower(const std::string &s)
{
    std::string r = s;
    for (size_t i = 0; i < r.size(); i++)
        r[i] = std::tolower(static_cast<unsigned char>(r[i]));
    return r;
}

std::string SessionManager::GenerateId()
{
    unsigned char buf[16];
    std::ifstream rnd("/dev/urandom", std::ios::in | std::ios::binary);
    rnd.read(reinterpret_cast<char *>(buf), sizeof(buf));

    static const char *hex = "0123456789abcdef";
    std::string id;
    for (int i = 0; i < 16; i++)
    {
        id += hex[buf[i] >> 4];
        id += hex[buf[i] & 0x0F];
    }
    return id;                                 // 32 7arf, ex: "a3f9..."
}

std::string SessionManager::Create()
{
    std::string id = GenerateId();
    Session s;
    s.expires = time(NULL) + _ttl;
    _sessions[id] = s;
    return id;
}

Session *SessionManager::Get(const std::string &id)
{
    std::map<std::string, Session>::iterator it = _sessions.find(id);
    if (it == _sessions.end())
        return NULL;
    if (it->second.expires < time(NULL))       // tsala
    {
        _sessions.erase(it);
        return NULL;
    }
    it->second.expires = time(NULL) + _ttl;    // jddd l-modda
    return &it->second;
}
void SessionManager::Destroy(const std::string &id)
{
    _sessions.erase(id);
}

bool GetHeader(const HttpRequest &req, const std::string &name, std::string &out)
{
    std::string lname = ToLower(name);
    for (size_t i = 0; i < req.headers.size(); i++)
    {
        if (ToLower(req.headers[i].name) == lname)
        {
            out = req.headers[i].value;
            return true;
        }
    }
    return false;
}

Session *SessionFromRequest(const HttpRequest &req, SessionManager &mgr, std::string &sid)
{
    std::string cookieHeader;
    if (!GetHeader(req, "Cookie", cookieHeader))
        return NULL;

    std::map<std::string, std::string> cookies = ParseCookies(cookieHeader);
    std::map<std::string, std::string>::iterator it = cookies.find("SID");
    if (it == cookies.end())
        return NULL;

    sid = it->second;
    return mgr.Get(sid);
}

void SetSessionCookie(Httpresponse &res, const std::string &sid, int maxAge)
{
    std::ostringstream ss;
    ss << "SID=" << sid << "; Path=/; HttpOnly; SameSite=Lax; Max-Age=" << maxAge;
    AddHeader(res, "Set-Cookie", ss.str());
}
static Httpresponse MakeRedirect(const std::string &target)
{
    Httpresponse res;
    res.version = "HTTP/1.1";
    res.statusCode = 302;
    res.reasonPhrase = reasonPhrase(302);
    AddHeader(res, "Location", target);
    SetContentLength(res);
    return res;
}

// body b7al: user=kenza&pass=1234
static bool GetFormField(const std::string &body, const std::string &key, std::string &out)
{
    std::string needle = key + "=";
    size_t pos = 0;
    while (pos < body.size())
    {
        size_t end = body.find('&', pos);
        if (end == std::string::npos)
            end = body.size();
        if (body.compare(pos, needle.size(), needle) == 0)
        {
            std::string raw = body.substr(pos + needle.size(), end - pos - needle.size());
            return UrlDecode(raw, out);
        }
        pos = end + 1;
    }
    return false;
}

Httpresponse HandleLogin(const HttpRequest &req, SessionManager &sessions)
{
    std::string user, pass;
    if (!GetFormField(req.body, "user", user) || !GetFormField(req.body, "pass", pass)
        || user != "hassan" || pass != "1234")        //  test
    {
        Httpresponse res;
        res.version = "HTTP/1.1";
        res.statusCode = 401;
        res.reasonPhrase = reasonPhrase(401);
        SetBody(res, "Invalid credentials\n");
        return res;
    }
    std::string sid = sessions.Create();
    sessions.Get(sid)->data["user"] = user;
    Httpresponse res = MakeRedirect("/profile");
    SetSessionCookie(res, sid, 3600);
    return res;
}

Httpresponse HandleLogout(const HttpRequest &req, SessionManager &sessions)
{
    std::string sid;
    if (SessionFromRequest(req, sessions, sid))
        sessions.Destroy(sid);
    Httpresponse res = MakeRedirect("/");
    SetSessionCookie(res, "", 0);                    // Max-Age=0 kaymsa7 cookie
    return res;
}
Httpresponse HandleProfile(const HttpRequest &req, SessionManager &sessions, ServerConfig &serv)
{
    std::string sid;
    Session *session = SessionFromRequest(req, sessions, sid);
    if (!session)
        return BuildErrorResponse(401, serv);

    Httpresponse res;
    res.version = "HTTP/1.1";
    res.statusCode = 200;
    res.reasonPhrase = reasonPhrase(200);
    AddHeader(res, "Content-Type", "text/plain");
    SetBody(res, "Hello " + session->data["user"] + "\n");
    return res;
}
void SessionManager::Cleanup()
{
    time_t now = time(NULL);
    std::map<std::string, Session>::iterator it = _sessions.begin();
    while (it != _sessions.end())
    {
        if (it->second.expires < now)
            _sessions.erase(it++);   // ++ 9bl erase, bach iterator ma ybqach m9tou3
        else
            ++it;
    }
}