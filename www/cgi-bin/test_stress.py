#!/usr/bin/env python3
"""
CGI Stress Test: Performance and Load Testing
Tests server behavior under various load conditions
"""
import os
import sys

test_type = os.getenv('QUERY_STRING', '').replace('test=', '')

print("Content-Type: text/html")
print()

if test_type == 'memory':
    # Test memory handling - allocate large string
    print("<html><body>")
    print("<h1>Memory Test</h1>")
    # Create a 1MB string
    large_data = "A" * (1024 * 1024)
    print(f"<p>Allocated {len(large_data)} bytes</p>")
    print("</body></html>")

elif test_type == 'cpu':
    # CPU intensive test
    print("<html><body>")
    print("<h1>CPU Test</h1>")
    # Calculate fibonacci
    def fib(n):
        if n <= 1:
            return n
        return fib(n-1) + fib(n-2)
    
    result = fib(30)
    print(f"<p>Fibonacci(30) = {result}</p>")
    print("</body></html>")

elif test_type == 'output':
    # Large output test
    print("<html><body>")
    print("<h1>Large Output Test</h1>")
    print("<pre>")
    for i in range(1000):
        print(f"Line {i}: " + "X" * 100)
    print("</pre>")
    print("</body></html>")

elif test_type == 'env_dump':
    # Environment dump (useful for debugging)
    print("<html><body>")
    print("<h1>Complete Environment Dump</h1>")
    print("<pre>")
    for key, value in sorted(os.environ.items()):
        print(f"{key} = {value}")
    print("</pre>")
    print("</body></html>")

else:
    # Menu
    print("<html>")
    print("<head><title>CGI Stress Tests</title></head>")
    print("<body>")
    print("<h1>CGI Stress Tests</h1>")
    print("<ul>")
    print("<li><a href='?test=memory'>Memory Allocation Test (1MB)</a></li>")
    print("<li><a href='?test=cpu'>CPU Intensive Test (Fibonacci)</a></li>")
    print("<li><a href='?test=output'>Large Output Test (100KB)</a></li>")
    print("<li><a href='?test=env_dump'>Environment Variable Dump</a></li>")
    print("</ul>")
    print("<h2>Performance Testing:</h2>")
    print("<p>Use these commands to test:</p>")
    print("<pre>")
    print("# Concurrent requests")
    print("for i in {1..10}; do curl http://localhost:8080/cgi-bin/test_stress.py &amp; done")
    print("")
    print("# ApacheBench")
    print("ab -n 100 -c 10 http://localhost:8080/cgi-bin/test_stress.py")
    print("</pre>")
    print("</body>")
    print("</html>")
