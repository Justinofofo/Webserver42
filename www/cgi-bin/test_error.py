#!/usr/bin/env python3
"""
CGI Test: Error Handling
Tests various error scenarios
"""
import os
import sys

test_type = os.getenv('QUERY_STRING', '').replace('test=', '')

if test_type == 'status_404':
    # Return 404 status
    print("Status: 404 Not Found")
    print("Content-Type: text/html")
    print()
    print("<html><body><h1>404 - Resource Not Found</h1></body></html>")

elif test_type == 'status_500':
    # Return 500 status
    print("Status: 500 Internal Server Error")
    print("Content-Type: text/html")
    print()
    print("<html><body><h1>500 - Internal Server Error</h1></body></html>")

elif test_type == 'crash':
    # Simulate a crash (exit with error code)
    sys.exit(1)

elif test_type == 'stderr':
    # Write to stderr
    print("Content-Type: text/html")
    print()
    print("<html><body><h1>Check server logs for stderr output</h1></body></html>")
    sys.stderr.write("ERROR: This is an error message to stderr\n")

elif test_type == 'infinite':
    # Infinite output (tests timeout handling)
    print("Content-Type: text/plain")
    print()
    i = 0
    while True:
        print(f"Line {i}: This is an infinite output test...")
        i += 1

elif test_type == 'large':
    # Large output
    print("Content-Type: text/plain")
    print()
    for i in range(10000):
        print(f"Line {i}: " + "A" * 100)

else:
    # Menu of error tests
    print("Content-Type: text/html")
    print()
    print("<html>")
    print("<head><title>CGI Error Tests</title></head>")
    print("<body>")
    print("<h1>CGI Error Handling Tests</h1>")
    print("<ul>")
    print("<li><a href='?test=status_404'>404 Status Code</a></li>")
    print("<li><a href='?test=status_500'>500 Status Code</a></li>")
    print("<li><a href='?test=crash'>Script Crash (exit 1)</a></li>")
    print("<li><a href='?test=stderr'>Stderr Output</a></li>")
    print("<li><a href='?test=infinite'>Infinite Output (timeout test)</a></li>")
    print("<li><a href='?test=large'>Large Output (10000 lines)</a></li>")
    print("</ul>")
    print("</body>")
    print("</html>")
