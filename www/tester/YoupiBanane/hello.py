#!/usr/bin/env python3
import os
import sys

method = os.environ.get("REQUEST_METHOD", "")
length = int(os.environ.get("CONTENT_LENGTH") or 0)
ctype = os.environ.get("CONTENT_TYPE", "")
body = sys.stdin.read(length) if length > 0 else ""

print("Content-Type: text/plain")
print()
print("METHOD:", method)
print("CONTENT_TYPE:", ctype)
print("CONTENT_LENGTH:", length)
print("QUERY_STRING:", os.environ.get("QUERY_STRING", ""))
print("BODY:", body)