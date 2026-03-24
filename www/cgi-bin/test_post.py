#!/usr/bin/env python3
"""
CGI Test: POST Requests
Tests handling of POST data with different content types
"""
import os
import sys
import urllib.parse

content_type = os.getenv("CONTENT_TYPE", "")
content_length = os.getenv("CONTENT_LENGTH", "0")
method = os.getenv("REQUEST_METHOD", "GET")

post_data = ""
if content_length and content_length.isdigit():
    try:
        length = int(content_length)
        if length > 0:
            post_data = sys.stdin.read(length)
    except:
        pass

print("Content-Type: text/html")
print()
print("<html>")
print("<head><title>CGI POST Request Test</title></head>")
print("<body>")
print("<h1>POST Request Test</h1>")

print("<h2>Request Information:</h2>")
print(f"<p><strong>Method:</strong> {method}</p>")
print(f"<p><strong>Content-Type:</strong> {content_type or '<em>not set</em>'}</p>")
print(f"<p><strong>Content-Length:</strong> {content_length}</p>")

print("<h2>Raw POST Data:</h2>")
if post_data:
    print(f"<pre>{post_data}</pre>")
    
    # Try to parse as form data
    if 'application/x-www-form-urlencoded' in content_type:
        print("<h2>Parsed Form Data:</h2>")
        try:
            params = urllib.parse.parse_qs(post_data)
            print("<table border='1' cellpadding='5'>")
            print("<tr><th>Field</th><th>Value(s)</th></tr>")
            for key, values in params.items():
                print(f"<tr><td><strong>{key}</strong></td><td>{', '.join(values)}</td></tr>")
            print("</table>")
        except:
            print("<p><em>Could not parse form data</em></p>")
else:
    print("<p><em>No POST data received</em></p>")

print("<h2>Test Form:</h2>")
print("<form method='POST' action=''>")
print("<p>Name: <input type='text' name='name' value='John Doe'></p>")
print("<p>Email: <input type='email' name='email' value='john@example.com'></p>")
print("<p>Message: <textarea name='message'>Hello from POST test!</textarea></p>")
print("<p><input type='submit' value='Submit POST'></p>")
print("</form>")

print("</body>")
print("</html>")
