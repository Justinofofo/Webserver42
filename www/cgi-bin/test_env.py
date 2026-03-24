#!/usr/bin/env python3
"""
CGI Test: Environment Variables
Tests that all CGI environment variables are properly set
"""
import os

print("Content-Type: text/html")
print()
print("<html>")
print("<head><title>CGI Environment Variables Test</title></head>")
print("<body>")
print("<h1>CGI Environment Variables</h1>")
print("<table border='1' cellpadding='5'>")
print("<tr><th>Variable</th><th>Value</th></tr>")

# Standard CGI environment variables
env_vars = [
    'REQUEST_METHOD',
    'QUERY_STRING',
    'CONTENT_TYPE',
    'CONTENT_LENGTH',
    'SCRIPT_NAME',
    'SCRIPT_FILENAME',
    'REQUEST_URI',
    'SERVER_NAME',
    'SERVER_PORT',
    'SERVER_PROTOCOL',
    'SERVER_SOFTWARE',
    'REMOTE_ADDR',
    'REMOTE_HOST',
    'GATEWAY_INTERFACE',
    'PATH_INFO',
    'PATH_TRANSLATED',
    'HTTP_HOST',
    'HTTP_USER_AGENT',
    'HTTP_ACCEPT',
    'HTTP_ACCEPT_LANGUAGE',
    'HTTP_ACCEPT_ENCODING',
    'HTTP_CONNECTION',
    'HTTP_COOKIE',
    'HTTP_REFERER'
]

for var in env_vars:
    value = os.getenv(var, '<em>not set</em>')
    print(f"<tr><td><strong>{var}</strong></td><td>{value}</td></tr>")

print("</table>")
print("</body>")
print("</html>")
