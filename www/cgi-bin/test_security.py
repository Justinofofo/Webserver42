#!/usr/bin/env python3
"""
CGI Security & Edge Case Tests
Tests for common security issues and edge cases
"""
import os
import sys

test_type = os.getenv('QUERY_STRING', '').replace('test=', '')

print("Content-Type: text/html")
print()

if test_type == 'xss':
    # XSS vulnerability test (demonstrates need for output escaping)
    query = os.getenv('QUERY_STRING', '')
    print("<html><body>")
    print("<h1>XSS Test</h1>")
    print(f"<p>Query String (RAW - UNSAFE): {query}</p>")
    
    # Safe version
    import html
    print(f"<p>Query String (ESCAPED - SAFE): {html.escape(query)}</p>")
    
    print("<p><strong>Test URLs:</strong></p>")
    print("<ul>")
    print("<li><a href='?test=xss&input=<script>alert(1)</script>'>XSS Attempt</a></li>")
    print("<li><a href='?test=xss&input=<img src=x onerror=alert(1)>'>Image XSS</a></li>")
    print("</ul>")
    print("</body></html>")

elif test_type == 'injection':
    # Command injection test (demonstrates need for input sanitization)
    print("<html><body>")
    print("<h1>Command Injection Test</h1>")
    print("<p><strong>Warning:</strong> Never pass user input directly to shell commands!</p>")
    
    user_input = os.getenv('QUERY_STRING', '').replace('test=injection&cmd=', '')
    if user_input and user_input != 'test=injection':
        print(f"<p>User input: {user_input}</p>")
        print("<p style='color: red;'>This demonstrates why input sanitization is critical!</p>")
    else:
        print("<p>Test with: ?test=injection&amp;cmd=ls</p>")
    
    print("</body></html>")

elif test_type == 'path_traversal':
    # Path traversal test
    print("<html><body>")
    print("<h1>Path Traversal Test</h1>")
    
    file_param = os.getenv('QUERY_STRING', '').replace('test=path_traversal&file=', '')
    print(f"<p>Requested file: {file_param}</p>")
    
    print("<p><strong>Test cases:</strong></p>")
    print("<ul>")
    print("<li>?test=path_traversal&amp;file=../../../etc/passwd</li>")
    print("<li>?test=path_traversal&amp;file=../../secret.txt</li>")
    print("</ul>")
    
    print("<p><strong>Protection:</strong> Always validate and sanitize file paths!</p>")
    print("</body></html>")

elif test_type == 'null_byte':
    # Null byte injection test
    print("<html><body>")
    print("<h1>Null Byte Test</h1>")
    
    query = os.getenv('QUERY_STRING', '')
    print(f"<p>Query length: {len(query)} bytes</p>")
    print(f"<p>Contains null byte: {chr(0) in query}</p>")
    
    print("<p>Test with: ?test=null_byte%00malicious</p>")
    print("</body></html>")

elif test_type == 'header_injection':
    # HTTP header injection test
    user_input = os.getenv('QUERY_STRING', '').replace('test=header_injection&name=', '')
    
    # UNSAFE - demonstrating the vulnerability
    print(f"X-User-Name: {user_input}")
    print("<html><body>")
    print("<h1>Header Injection Test</h1>")
    print(f"<p>User input was placed in header: {user_input}</p>")
    print("<p>Try: ?test=header_injection&amp;name=Test%0D%0AX-Injected: true</p>")
    print("<p><strong>Protection:</strong> Always sanitize input before using in headers!</p>")
    print("</body></html>")

elif test_type == 'large_header':
    # Large header test
    print("<html><body>")
    print("<h1>Large Header Test</h1>")
    
    # Check for large headers
    headers_size = sum(len(k) + len(v) for k, v in os.environ.items() if k.startswith('HTTP_'))
    print(f"<p>Total request headers size: {headers_size} bytes</p>")
    
    print("<p>Send large headers:</p>")
    print("<pre>curl -H 'X-Large: ")
    print("A" * 100)
    print("...' http://localhost:8080/cgi-bin/test_security.py?test=large_header</pre>")
    print("</body></html>")

elif test_type == 'unicode':
    # Unicode handling test
    print("<html><body>")
    print("<h1>Unicode Test</h1>")
    
    query = os.getenv('QUERY_STRING', '')
    print(f"<p>Query: {query}</p>")
    
    print("<p><strong>Test cases:</strong></p>")
    print("<ul>")
    print("<li><a href='?test=unicode&text=Hello%20%E4%B8%96%E7%95%8C'>Chinese characters</a></li>")
    print("<li><a href='?test=unicode&text=%F0%9F%98%80%F0%9F%91%8D'>Emoji</a></li>")
    print("<li><a href='?test=unicode&text=%C3%A9%C3%A0%C3%BC'>Accented characters</a></li>")
    print("</ul>")
    print("</body></html>")

elif test_type == 'empty_values':
    # Empty and missing values test
    print("<html><body>")
    print("<h1>Empty Values Test</h1>")
    
    print("<table border='1'>")
    print("<tr><th>Variable</th><th>Value</th><th>Status</th></tr>")
    
    vars_to_check = ['QUERY_STRING', 'CONTENT_TYPE', 'CONTENT_LENGTH', 'HTTP_USER_AGENT']
    for var in vars_to_check:
        value = os.getenv(var)
        status = "✓ Set" if value else "✗ Not set"
        display = value if value else "<em>empty</em>"
        print(f"<tr><td>{var}</td><td>{display}</td><td>{status}</td></tr>")
    
    print("</table>")
    print("</body></html>")

elif test_type == 'special_methods':
    # Test special HTTP methods
    method = os.getenv('REQUEST_METHOD', 'UNKNOWN')
    
    print("<html><body>")
    print("<h1>Special HTTP Methods Test</h1>")
    print(f"<p><strong>Current Method:</strong> {method}</p>")
    
    print("<p>Test with:</p>")
    print("<pre>")
    print("curl -X OPTIONS http://localhost:8080/cgi-bin/test_security.py?test=special_methods")
    print("curl -X HEAD http://localhost:8080/cgi-bin/test_security.py?test=special_methods")
    print("curl -X TRACE http://localhost:8080/cgi-bin/test_security.py?test=special_methods")
    print("curl -X CONNECT http://localhost:8080/cgi-bin/test_security.py?test=special_methods")
    print("</pre>")
    print("</body></html>")

else:
    # Menu
    print("<html>")
    print("<head>")
    print("<title>CGI Security & Edge Case Tests</title>")
    print("<style>")
    print("body { font-family: Arial, sans-serif; margin: 20px; }")
    print("h1 { color: #d9534f; }")
    print("ul { line-height: 1.8; }")
    print(".warning { background: #fff3cd; border-left: 4px solid #ffc107; padding: 10px; margin: 10px 0; }")
    print("</style>")
    print("</head>")
    print("<body>")
    print("<h1>⚠️ CGI Security & Edge Case Tests</h1>")
    
    print("<div class='warning'>")
    print("<strong>Warning:</strong> These tests demonstrate potential security vulnerabilities. ")
    print("Use them to ensure your CGI implementation properly handles malicious input.")
    print("</div>")
    
    print("<h2>Security Tests:</h2>")
    print("<ul>")
    print("<li><a href='?test=xss'>Cross-Site Scripting (XSS)</a> - Output escaping test</li>")
    print("<li><a href='?test=injection'>Command Injection</a> - Input sanitization test</li>")
    print("<li><a href='?test=path_traversal'>Path Traversal</a> - File access security</li>")
    print("<li><a href='?test=null_byte'>Null Byte Injection</a> - String termination test</li>")
    print("<li><a href='?test=header_injection'>HTTP Header Injection</a> - Header security</li>")
    print("</ul>")
    
    print("<h2>Edge Case Tests:</h2>")
    print("<ul>")
    print("<li><a href='?test=large_header'>Large Headers</a> - Header size limits</li>")
    print("<li><a href='?test=unicode'>Unicode Handling</a> - Multibyte character test</li>")
    print("<li><a href='?test=empty_values'>Empty/Missing Values</a> - Null handling</li>")
    print("<li><a href='?test=special_methods'>Special HTTP Methods</a> - OPTIONS, HEAD, etc.</li>")
    print("</ul>")
    
    print("<h2>Advanced Tests (Use curl):</h2>")
    print("<pre>")
    print("# Test with missing Content-Type")
    print("curl -X POST -d 'data' http://localhost:8080/cgi-bin/test_security.py")
    print("")
    print("# Test with malformed Content-Length")
    print("curl -X POST -H 'Content-Length: invalid' -d 'data' http://localhost:8080/cgi-bin/test_security.py")
    print("")
    print("# Test very long query string")
    print("curl 'http://localhost:8080/cgi-bin/test_security.py?")
    print("A" * 50)
    print("...'")
    print("")
    print("# Test multiple Content-Type headers")
    print("curl -H 'Content-Type: text/html' -H 'Content-Type: application/json' \\")
    print("  http://localhost:8080/cgi-bin/test_security.py")
    print("</pre>")
    
    print("</body>")
    print("</html>")
