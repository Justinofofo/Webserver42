#!/usr/bin/env python3
"""
CGI Test: JSON Response
Tests returning JSON data instead of HTML
"""
import os
import sys
import json

content_length = os.getenv("CONTENT_LENGTH", "0")
method = os.getenv("REQUEST_METHOD", "GET")
query_string = os.getenv("QUERY_STRING", "")

# Read POST data if present
post_data = ""
if content_length and content_length.isdigit():
    try:
        length = int(content_length)
        if length > 0:
            post_data = sys.stdin.read(length)
    except:
        pass

# Build response data
response = {
    "status": "success",
    "message": "CGI JSON response test",
    "request": {
        "method": method,
        "queryString": query_string,
        "contentLength": content_length,
        "contentType": os.getenv("CONTENT_TYPE", ""),
    },
    "environment": {
        "serverName": os.getenv("SERVER_NAME", ""),
        "serverPort": os.getenv("SERVER_PORT", ""),
        "scriptName": os.getenv("SCRIPT_NAME", ""),
    }
}

if post_data:
    response["request"]["postData"] = post_data
    try:
        response["request"]["parsedJson"] = json.loads(post_data)
    except:
        pass

# Output JSON response
print("Content-Type: application/json")
print()
print(json.dumps(response, indent=2))
