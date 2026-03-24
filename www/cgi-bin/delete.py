#!/usr/bin/env python3
"""
CGI DELETE handler — remove files from ../uploads safely.

Usage:
  DELETE /cgi-bin/delete.py?file=arquivo.txt
  DELETE /cgi-bin/delete.py?file=uploads/arquivo.txt
"""

import json
import os
import sys
from urllib.parse import parse_qs, unquote_plus

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
UPLOAD_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "uploads"))
METHOD = os.environ.get("REQUEST_METHOD", "GET").upper()
QUERY_STRING = os.environ.get("QUERY_STRING", "")


def send_json(status_line, payload):
    body = json.dumps(payload)
    sys.stdout.write(f"Status: {status_line}\r\n")
    sys.stdout.write("Content-Type: application/json\r\n")
    sys.stdout.write(f"Content-Length: {len(body)}\r\n")
    sys.stdout.write("\r\n")
    sys.stdout.write(body)


def normalize_filename(raw_file):
    value = unquote_plus((raw_file or "").strip())

    if value.startswith("uploads/"):
        value = value[len("uploads/"):]

    value = value.replace("\\", "/")

    if not value or "/" in value:
        return None

    if value in (".", ".."):
        return None

    return value


if METHOD != "DELETE":
    send_json("405 Method Not Allowed", {
        "ok": False,
        "error": "Method not allowed. Use DELETE.",
        "allowed": ["DELETE"],
        "example": "/cgi-bin/delete.py?file=arquivo.txt"
    })
    sys.exit(0)

params = parse_qs(QUERY_STRING, keep_blank_values=True)
raw_file = params.get("file", [""])[0]
filename = normalize_filename(raw_file)

if not filename:
    send_json("400 Bad Request", {
        "ok": False,
        "error": "Invalid or missing 'file' query parameter."
    })
    sys.exit(0)

abs_path = os.path.normpath(os.path.join(UPLOAD_DIR, filename))

if not abs_path.startswith(UPLOAD_DIR + os.sep):
    send_json("403 Forbidden", {
        "ok": False,
        "error": "Access denied."
    })
    sys.exit(0)

if not os.path.exists(abs_path):
    send_json("404 Not Found", {
        "ok": False,
        "error": "File not found.",
        "file": filename
    })
    sys.exit(0)

if not os.path.isfile(abs_path):
    send_json("400 Bad Request", {
        "ok": False,
        "error": "Target is not a regular file.",
        "file": filename
    })
    sys.exit(0)

try:
    os.remove(abs_path)
except OSError as exc:
    send_json("500 Internal Server Error", {
        "ok": False,
        "error": "Could not delete file.",
        "detail": str(exc),
        "file": filename
    })
    sys.exit(0)

send_json("200 OK", {
    "ok": True,
    "message": "File deleted successfully.",
    "file": filename
})
