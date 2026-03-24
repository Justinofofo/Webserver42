#!/usr/bin/env python3
import os
import sys

content_length = os.getenv("CONTENT_LENGTH")
post_data = ""

if content_length:
    try:
        length = int(content_length)
        post_data = sys.stdin.read(length)
    except ValueError:
        pass

print("Content-Type: text/plain")
print()
print("POST Echo CGI")
print("=" * 50)
print()
print("Method:", os.getenv("REQUEST_METHOD"))
print("Content-Type:", os.getenv("CONTENT_TYPE", "N/A"))
print("Content-Length:", content_length or "N/A")
print()
print("Received POST Data:")
print(post_data if post_data else "(empty)")
