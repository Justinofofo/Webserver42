#!/usr/bin/env python3
"""
CGI Test: GET Requests with Query Parameters
Tests parsing of query strings and GET parameters
"""
import os
import urllib.parse

print("Content-Type: text/html")
print()

query_string = os.getenv('QUERY_STRING', '')
params = urllib.parse.parse_qs(query_string)

print("<html>")
print("<head><title>CGI GET Request Test</title></head>")
print("<body>")
print("<h1>GET Request Test</h1>")
print(f"<p><strong>Request Method:</strong> {os.getenv('REQUEST_METHOD')}</p>")
print(f"<p><strong>Raw Query String:</strong> {query_string or '<em>empty</em>'}</p>")

print("<h2>Parsed Parameters:</h2>")
if params:
    print("<table border='1' cellpadding='5'>")
    print("<tr><th>Parameter</th><th>Value(s)</th></tr>")
    for key, values in params.items():
        print(f"<tr><td><strong>{key}</strong></td><td>{', '.join(values)}</td></tr>")
    print("</table>")
else:
    print("<p><em>No parameters received</em></p>")

print("<h2>Test this script:</h2>")
print("<ul>")
print("<li><a href='?name=John&age=30'>Simple parameters</a></li>")
print("<li><a href='?name=Alice&name=Bob&color=blue'>Multiple values</a></li>")
print("<li><a href='?message=Hello%20World'>URL encoded</a></li>")
print("<li><a href='?a=1&b=2&c=3&d=4&e=5'>Many parameters</a></li>")
print("</ul>")

print("</body>")
print("</html>")
