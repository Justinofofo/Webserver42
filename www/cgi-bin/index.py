#!/usr/bin/env python3
"""
CGI Test Index
Displays all available CGI tests with links
"""

print("Content-Type: text/html")
print()

html = """
<!DOCTYPE html>
<html>
<head>
    <title>WebServer CGI Test Suite</title>
    <style>
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            max-width: 1200px;
            margin: 0 auto;
            padding: 20px;
            background: #f5f5f5;
        }
        h1 {
            color: #333;
            border-bottom: 3px solid #4CAF50;
            padding-bottom: 10px;
        }
        h2 {
            color: #555;
            margin-top: 30px;
            border-left: 4px solid #4CAF50;
            padding-left: 10px;
        }
        .test-card {
            background: white;
            padding: 15px;
            margin: 10px 0;
            border-radius: 5px;
            box-shadow: 0 2px 5px rgba(0,0,0,0.1);
        }
        .test-card h3 {
            margin: 0 0 10px 0;
            color: #4CAF50;
        }
        .test-card p {
            margin: 5px 0;
            color: #666;
        }
        .test-link {
            display: inline-block;
            background: #4CAF50;
            color: white;
            padding: 8px 15px;
            text-decoration: none;
            border-radius: 3px;
            margin-top: 10px;
        }
        .test-link:hover {
            background: #45a049;
        }
        .category {
            background: #e8f5e9;
            padding: 20px;
            margin: 20px 0;
            border-radius: 5px;
        }
        .warning {
            background: #fff3cd;
            border-left: 4px solid #ffc107;
            padding: 15px;
            margin: 20px 0;
        }
        .info {
            background: #d1ecf1;
            border-left: 4px solid #17a2b8;
            padding: 15px;
            margin: 20px 0;
        }
        code {
            background: #f4f4f4;
            padding: 2px 6px;
            border-radius: 3px;
            font-family: 'Courier New', monospace;
        }
    </style>
</head>
<body>
    <h1>🚀 WebServer CGI Test Suite</h1>
    
    <div class="info">
        <strong>Welcome!</strong> This page provides access to all CGI test scripts. 
        Click on any test below to run it, or use the automated test suite for comprehensive testing.
    </div>

    <div class="category">
        <h2>📋 Quick Start</h2>
        <div class="test-card">
            <h3>Run Automated Test Suite</h3>
            <p>Execute all tests automatically from the command line:</p>
            <code>./test_cgi_suite.sh</code>
        </div>
    </div>

    <div class="category">
        <h2>🔰 Basic Tests</h2>
        
        <div class="test-card">
            <h3>Hello World</h3>
            <p>Basic CGI script that displays request information.</p>
            <p><strong>Tests:</strong> Basic execution, environment variables</p>
            <a href="/cgi-bin/hello.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Echo Script</h3>
            <p>Echoes back POST data received by the server.</p>
            <p><strong>Tests:</strong> POST data handling, STDIN reading</p>
            <a href="/cgi-bin/echo.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Shell Script Test</h3>
            <p>Tests shell script execution as CGI.</p>
            <p><strong>Tests:</strong> Shell script support, env vars in bash</p>
            <a href="/cgi-bin/test.sh" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>🔍 Environment & Configuration</h2>
        
        <div class="test-card">
            <h3>Environment Variables</h3>
            <p>Displays all CGI environment variables set by the server.</p>
            <p><strong>Tests:</strong> REQUEST_METHOD, QUERY_STRING, HTTP headers, etc.</p>
            <a href="/cgi-bin/test_env.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Headers & Cookies</h3>
            <p>Tests custom response headers and cookie setting.</p>
            <p><strong>Tests:</strong> Set-Cookie, custom headers, cache control</p>
            <a href="/cgi-bin/test_headers.py" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>📥 Request Testing</h2>
        
        <div class="test-card">
            <h3>GET Parameters</h3>
            <p>Tests query string parsing and GET parameter handling.</p>
            <p><strong>Tests:</strong> URL encoding, multiple values, special characters</p>
            <a href="/cgi-bin/test_get.py" class="test-link">Run Test</a>
            <a href="/cgi-bin/test_get.py?name=John&age=30" class="test-link">With Parameters</a>
        </div>
        
        <div class="test-card">
            <h3>POST Requests</h3>
            <p>Tests POST data handling with different content types.</p>
            <p><strong>Tests:</strong> Form data, large POST, empty POST</p>
            <a href="/cgi-bin/test_post.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>File Upload</h3>
            <p>Tests multipart/form-data and file upload handling.</p>
            <p><strong>Tests:</strong> Multipart parsing, file uploads, boundaries</p>
            <a href="/cgi-bin/test_upload.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>HTTP Methods</h3>
            <p>Tests different HTTP methods (GET, POST, DELETE).</p>
            <p><strong>Tests:</strong> Method detection, POST data with methods</p>
            <a href="/cgi-bin/test_methods.sh" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>📤 Response Testing</h2>
        
        <div class="test-card">
            <h3>JSON Response</h3>
            <p>Tests returning JSON data instead of HTML.</p>
            <p><strong>Tests:</strong> JSON content-type, JSON parsing</p>
            <a href="/cgi-bin/test_json.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Redirects</h3>
            <p>Tests HTTP redirects with various status codes.</p>
            <p><strong>Tests:</strong> 301, 302, absolute/relative URLs</p>
            <a href="/cgi-bin/test_redirect.py" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Error Handling</h3>
            <p>Tests various error scenarios and edge cases.</p>
            <p><strong>Tests:</strong> 404, 500, crashes, stderr, large output</p>
            <a href="/cgi-bin/test_error.py" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>⚡ Performance & Stress</h2>
        
        <div class="test-card">
            <h3>Timeout Tests</h3>
            <p>Tests CGI timeout handling with delays.</p>
            <p><strong>Tests:</strong> Script delays, timeout configuration</p>
            <a href="/cgi-bin/test_timeout.sh" class="test-link">Run Test</a>
        </div>
        
        <div class="test-card">
            <h3>Stress Tests</h3>
            <p>Performance and load testing scripts.</p>
            <p><strong>Tests:</strong> Memory, CPU, large output, concurrency</p>
            <a href="/cgi-bin/test_stress.py" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>🔒 Security & Edge Cases</h2>
        
        <div class="warning">
            <strong>⚠️ Warning:</strong> These tests demonstrate potential security vulnerabilities. 
            Use them to verify your CGI implementation properly handles malicious input.
        </div>
        
        <div class="test-card">
            <h3>Security Tests</h3>
            <p>Tests for common security vulnerabilities.</p>
            <p><strong>Tests:</strong> XSS, injection, path traversal, header injection</p>
            <a href="/cgi-bin/test_security.py" class="test-link">Run Test</a>
        </div>
    </div>

    <div class="category">
        <h2>📚 Documentation</h2>
        
        <div class="test-card">
            <h3>Test Guide</h3>
            <p>Comprehensive documentation for all CGI tests.</p>
            <p>Location: <code>CGI_TEST_GUIDE.md</code></p>
        </div>
        
        <div class="test-card">
            <h3>Integration Guide</h3>
            <p>Guide for integrating CGI into the WebServer.</p>
            <p>Location: <code>CGI_INTEGRATION_GUIDE.txt</code></p>
        </div>
    </div>

    <div class="category">
        <h2>🛠️ Command Line Testing</h2>
        <p>Quick curl commands for testing:</p>
        <pre><code># GET request with parameters
curl "http://localhost:8080/cgi-bin/test_get.py?name=John&age=30"

# POST request with form data
curl -X POST -d "name=Alice&email=test@example.com" \\
  http://localhost:8080/cgi-bin/test_post.py

# POST JSON data
curl -X POST -H "Content-Type: application/json" \\
  -d '{"test":"data"}' http://localhost:8080/cgi-bin/test_json.py

# View response headers
curl -I http://localhost:8080/cgi-bin/test_headers.py

# Test redirects
curl -L http://localhost:8080/cgi-bin/test_redirect.py?type=relative

# Upload file
curl -X POST -F "file=@test.txt" \\
  http://localhost:8080/cgi-bin/test_upload.py

# Run automated test suite
./test_cgi_suite.sh</code></pre>
    </div>

    <div style="text-align: center; margin-top: 40px; padding: 20px; color: #999;">
        <p>WebServer CGI Test Suite v1.0</p>
        <p>All tests can also be run via the automated test suite: <code>./test_cgi_suite.sh</code></p>
    </div>

</body>
</html>
"""

print(html)
