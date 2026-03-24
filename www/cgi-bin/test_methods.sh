#!/bin/bash
# CGI Test: HTTP Methods
# Tests different HTTP methods

echo "Content-Type: text/html"
echo ""

echo "<html>"
echo "<head><title>HTTP Methods Test</title></head>"
echo "<body>"
echo "<h1>HTTP Methods Test</h1>"
echo "<p><strong>Request Method:</strong> $REQUEST_METHOD</p>"
echo "<p><strong>Query String:</strong> $QUERY_STRING</p>"
echo "<p><strong>Content Type:</strong> $CONTENT_TYPE</p>"
echo "<p><strong>Content Length:</strong> $CONTENT_LENGTH</p>"

case "$REQUEST_METHOD" in
    GET)
        echo "<p style='color: green;'>✓ GET request handled successfully</p>"
        ;;
    POST)
        echo "<p style='color: green;'>✓ POST request handled successfully</p>"
        # Read POST data
        if [ -n "$CONTENT_LENGTH" ] && [ "$CONTENT_LENGTH" -gt 0 ]; then
            echo "<h2>POST Data:</h2>"
            echo "<pre>"
            head -c $CONTENT_LENGTH
            echo "</pre>"
        fi
        ;;
    DELETE)
        echo "<p style='color: green;'>✓ DELETE request handled successfully</p>"
        ;;
    PUT)
        echo "<p style='color: orange;'>⚠ PUT request received</p>"
        ;;
    *)
        echo "<p style='color: red;'>✗ Unknown method: $REQUEST_METHOD</p>"
        ;;
esac

echo "</body>"
echo "</html>"
