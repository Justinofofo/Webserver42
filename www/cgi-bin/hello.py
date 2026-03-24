#!/usr/bin/env python3
import os

print("Content-Type: text/html")
print()
print("<html>")
print("<head><title>CGI Test</title></head>")
print("<body>")
print("<h1>Hello from CGI!</h1>")
print(f"<p>Method: <strong>{os.getenv('REQUEST_METHOD')}</strong></p>")
print(f"<p>Query: <strong>{os.getenv('QUERY_STRING', 'none')}</strong></p>")
print(f"<p>Script: <strong>{os.getenv('SCRIPT_NAME')}</strong></p>")
print("</body>")
print("</html>")
