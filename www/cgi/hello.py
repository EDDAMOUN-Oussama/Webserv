#!/usr/bin/env python3
# OUSSAMA: first CGI test script; Hassan will parse returned CGI headers.
import time

time.sleep(20)
print("Content-Type: text/plain")
print()
print("Hello from Python CGI!")
