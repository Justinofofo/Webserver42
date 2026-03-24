#!/usr/bin/env python3
"""
CGI Test: Custom Headers
Tests setting custom response headers, cookies, etc.
"""
import os
from datetime import datetime

print("Content-Type: text/html")
print("X-Custom-Header: CGI-Test-Value")
print("X-Timestamp: " + datetime.now().isoformat())
print("Set-Cookie: test_cookie=value123; Path=/")
print("Set-Cookie: another_cookie=abc; Path=/; HttpOnly")
print("Cache-Control: no-cache, no-store, must-revalidate")
print()

print("<html>")
print("<head><title>CGI Headers Test</title></head>")
print("<body>")
print("<h1>Custom Headers Test</h1>")

print("<p>This response includes the following custom headers:</p>")
print("<ul>")
print("<li><code>X-Custom-Header: CGI-Test-Value</code></li>")
print("<li><code>X-Timestamp: " + datetime.now().isoformat() + "</code></li>")
print("<li><code>Set-Cookie: test_cookie=value123</code></li>")
print("<li><code>Set-Cookie: another_cookie=abc</code></li>")
print("<li><code>Cache-Control: no-cache, no-store, must-revalidate</code></li>")
print("</ul>")

print("<h2>Request Headers (via CGI environment):</h2>")
print("<table border='1' cellpadding='5'>")
print("<tr><th>Header</th><th>Value</th></tr>")

for key, value in os.environ.items():
    if key.startswith('HTTP_'):
        header_name = key[5:].replace('_', '-').title()
        print(f"<tr><td><strong>{header_name}</strong></td><td>{value}</td></tr>")

print("</table>")

print("<p>Check your browser's developer tools (Network tab) to see the response headers.</p>")

print("</body>")
print("</html>")
