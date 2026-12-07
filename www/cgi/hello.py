#!/usr/bin/env python3
import os
print("Content-Type: text/plain\r\n\r\n", end="")
for k in ["REQUEST_METHOD", "QUERY_STRING", "PATH_INFO", "SCRIPT_NAME",
          "CONTENT_LENGTH", "REMOTE_ADDR", "REMOTE_PORT", "SERVER_PORT"]:
    print(k, "=", os.environ.get(k))