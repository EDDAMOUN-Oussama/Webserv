#!/usr/bin/env python3
import os, sys
n = int(os.environ.get("CONTENT_LENGTH") or 0)
body = sys.stdin.read(n) if n else ""
print("Content-Type: text/plain\r\n\r\n", end="")
print("received %d bytes:" % len(body))
print(body)