#!/usr/bin/env python3
"""
CGI Test: Redirects
Tests HTTP redirects via Location header
"""
import os

test_type = os.getenv('QUERY_STRING', '').replace('type=', '')

if test_type == 'absolute':
    print("Status: 302 Found")
    print("Location: http://www.example.com/")
    print("Content-Type: text/html")
    print()
    print("<html><body>Redirecting to example.com...</body></html>")

elif test_type == 'relative':
    print("Status: 302 Found")
    print("Location: /cgi-bin/hello.py")
    print("Content-Type: text/html")
    print()
    print("<html><body>Redirecting to hello.py...</body></html>")

elif test_type == '301':
    print("Status: 301 Moved Permanently")
    print("Location: /cgi-bin/test_env.py")
    print("Content-Type: text/html")
    print()
    print("<html><body>Permanently moved to test_env.py...</body></html>")

else:
    print("Content-Type: text/html")
    print()
    print("<html>")
    print("<head><title>CGI Redirect Tests</title></head>")
    print("<body>")
    print("<h1>CGI Redirect Tests</h1>")
    print("<ul>")
    print("<li><a href='?type=absolute'>Absolute URL Redirect (302)</a></li>")
    print("<li><a href='?type=relative'>Relative URL Redirect (302)</a></li>")
    print("<li><a href='?type=301'>Permanent Redirect (301)</a></li>")
    print("</ul>")
    print("</body>")
    print("</html>")
