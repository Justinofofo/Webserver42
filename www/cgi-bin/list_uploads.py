#!/usr/bin/env python3
"""
CGI script — returns a JSON array of filenames currently in the uploads directory.
"""
import os
import json
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
UPLOAD_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, '..', 'uploads'))

try:
    files = sorted(
        f for f in os.listdir(UPLOAD_DIR)
        if os.path.isfile(os.path.join(UPLOAD_DIR, f))
    )
except Exception:
    files = []

body = json.dumps({"files": files})
sys.stdout.write("Content-Type: application/json\r\n")
sys.stdout.write(f"Content-Length: {len(body)}\r\n")
sys.stdout.write("\r\n")
sys.stdout.write(body)
