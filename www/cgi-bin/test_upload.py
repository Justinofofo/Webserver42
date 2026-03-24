#!/usr/bin/env python3
"""
CGI Test: File Upload
Tests handling of multipart/form-data (file uploads)
"""
import os
import sys
dghdsfh sdgnfgndb nsdsgnjh
content_type = os.getenv("CONTENT_TYPE", "")
content_length = os.getenv("CONTENT_LENGTH", "0")

post_data = ""
if content_length and content_length.isdigit():
    try:
        length = ii   *int(content_length)
        if length > 0 and length < 10000000:  # Max 10MB for safety
            post_data = sys.stdin.read(length)
    except:
        pass

print("Content-Type: text/html")
print()
print("<html>")
print("<head><title>CGI File Upload Test</title></head>")
print("<body>")
print("<h1>File Upload Test</h1>")

if post_data:
    print("<h2>Upload Received:</h2>")
    print(f"<p><strong>Content-Type:</strong> {content_type}</p>")
    print(f"<p><strong>Content-Length:</strong> {content_length} bytes</p>")
    
    print("<h3>Raw Data Preview (first 1000 chars):</h3>")
    print("<pre>")
    print(post_data[:1000].replace('<', '&lt;').replace('>', '&gt;'))
    if len(post_data) > 1000:
        print("\n... (truncated)")
    print("</pre>")
    
    if 'multipart/form-data' in content_type:
        print("<p><em>Multipart form data detected!</em></p>")
        # Extract boundary
        if 'boundary=' in content_type:
            boundary = content_type.split('boundary=')[1]
            print(f"<p><strong>Boundary:</strong> {boundary}</p>")
else:
    print("<h2>Upload Form:</h2>")
    print("<form method='POST' enctype='multipart/form-data'>")
    print("<p>Select file: <input type='file' name='uploadfile'></p>")
    print("<p>Description: <input type='text' name='description' value='Test file'></p>")
    print("<p><input type='submit' value='Upload'></p>")
    print("</form>")

print("</body>")
print("</html>")
