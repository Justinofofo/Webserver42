#!/bin/bash
# CGI Test: Timeout
# Tests CGI timeout handling by sleeping

echo "Content-Type: text/plain"
echo ""

echo "Sleeping for 240 seconds (may timeout)..."
sleep 240
echo "Woke up after 240 seconds"


