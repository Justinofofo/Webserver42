#!/bin/sh
echo "Content-Type: text/plain"
echo ""
echo "Hello from Shell CGI!"
echo "Method: $REQUEST_METHOD"
echo "Query: $QUERY_STRING"
