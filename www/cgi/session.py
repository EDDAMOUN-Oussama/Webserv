#!/usr/bin/env python3
# Session and cookie demo for webserv (CGI).
# Put it in www/cgi/session.py and run: chmod +x www/cgi/session.py
#
# Actions (QUERY_STRING):
#   ?action=status   show the cookie received and the session (creates nothing)
#   ?action=visit    create a session if needed and increment its visit counter
#   ?action=logout   destroy the session and expire the cookie
#   POST ?action=login   body: user=<name>, binds a user name to the session
#
# Session data is stored in /tmp/webserv_sessions/<id>.json (outside the web root).

import os
import sys
import json
import time

SESSION_DIR = "/tmp/webserv_sessions"
MAX_AGE = 120  # seconds of inactivity before the session expires

os.makedirs(SESSION_DIR, exist_ok=True)


def parse_query(qs):
    result = {}
    for part in qs.split("&"):
        if "=" in part:
            k, v = part.split("=", 1)
            result[k] = v
    return result


def parse_cookies(raw):
    cookies = {}
    for part in raw.split(";"):
        if "=" in part:
            k, v = part.strip().split("=", 1)
            cookies[k] = v
    return cookies


def valid_sid(sid):
    # hex only: prevents path traversal through the cookie value
    return len(sid) == 32 and all(c in "0123456789abcdef" for c in sid)


def session_path(sid):
    return os.path.join(SESSION_DIR, sid + ".json")


def load_session(sid):
    if not sid or not valid_sid(sid):
        return None
    try:
        with open(session_path(sid)) as f:
            data = json.load(f)
    except (OSError, ValueError):
        return None
    if time.time() - data.get("last", 0) > MAX_AGE:
        try:
            os.remove(session_path(sid))
        except OSError:
            pass
        return None
    return data


def save_session(sid, data):
    data["last"] = time.time()
    with open(session_path(sid), "w") as f:
        json.dump(data, f)


def new_session():
    sid = os.urandom(16).hex()
    data = {"user": None, "visits": 0, "created": time.time(), "last": time.time()}
    save_session(sid, data)
    return sid, data


def reply(lines, body, status=None):
    out = []
    if status:
        out.append("Status: " + status)
    out.append("Content-Type: text/plain")
    out.extend(lines)
    sys.stdout.write("\r\n".join(out) + "\r\n\r\n" + body)
    sys.stdout.flush()


def cookie_header(sid):
    return "Set-Cookie: sid=%s; Path=/; Max-Age=%d; HttpOnly; SameSite=Lax" % (sid, MAX_AGE)


query = parse_query(os.environ.get("QUERY_STRING", ""))
action = query.get("action", "status")
method = os.environ.get("REQUEST_METHOD", "GET")
raw_cookie = os.environ.get("HTTP_COOKIE", "")
cookies = parse_cookies(raw_cookie)
sid = cookies.get("sid", "")
session = load_session(sid)

headers = []
notes = []

if action == "logout":
    if session is not None:
        try:
            os.remove(session_path(sid))
        except OSError:
            pass
        notes.append("session %s destroyed" % sid)
    else:
        notes.append("no valid session to destroy")
    headers.append("Set-Cookie: sid=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax")
    session = None

elif action in ("visit", "login"):
    if session is None:
        sid, session = new_session()
        headers.append(cookie_header(sid))
        notes.append("NEW session created, Set-Cookie sent")
    else:
        headers.append(cookie_header(sid))  # refresh the expiry
        notes.append("existing session found from the cookie")

    if action == "visit":
        session["visits"] += 1
    else:
        if method != "POST":
            reply([], "login needs POST\n", "405 Method Not Allowed")
            sys.exit(0)
        length = int(os.environ.get("CONTENT_LENGTH") or 0)
        body = sys.stdin.read(length) if length else ""
        user = parse_query(body).get("user", "").strip()
        if not user:
            reply([], "missing user\n", "400 Bad Request")
            sys.exit(0)
        session["user"] = user
        notes.append("user bound to the session")
    save_session(sid, session)

else:  # status
    if session is None:
        notes.append("no valid session (no cookie, unknown id, or expired)")
    else:
        notes.append("valid session")

text = "action          : %s\n" % action
text += "method          : %s\n" % method
text += "Cookie received : %s\n" % (raw_cookie if raw_cookie else "(none)")
text += "session id      : %s\n" % (sid if session else "(none)")
if session:
    text += "user            : %s\n" % (session["user"] or "(anonymous)")
    text += "visits          : %d\n" % session["visits"]
    text += "created         : %s\n" % time.strftime("%H:%M:%S", time.localtime(session["created"]))
    text += "expires after   : %d s of inactivity\n" % MAX_AGE
text += "\n" + "\n".join("- " + n for n in notes) + "\n"

reply(headers, text)