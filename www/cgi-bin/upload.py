#!/usr/bin/env python3
"""
CGI Upload Handler — no deprecated 'cgi' module required.
Accepts multipart/form-data POST and raw-body POST.
Saves uploaded files to  ./www/uploads/  (sibling of cgi-bin/).
Serves an HTML upload form on GET.
"""
import os
import sys
import html
import time
import re

# ── Paths ──────────────────────────────────────────────────────────────────
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
UPLOAD_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, '..', 'uploads'))
os.makedirs(UPLOAD_DIR, exist_ok=True)

METHOD       = os.environ.get('REQUEST_METHOD', 'GET').upper()
CONTENT_TYPE = os.environ.get('CONTENT_TYPE', '')
CONTENT_LEN  = int(os.environ.get('CONTENT_LENGTH', '0') or '0')


# ── HTML helpers ───────────────────────────────────────────────────────────
def write(text):
    sys.stdout.write(text)

def html_page(title, body):
    write(
        "Content-Type: text/html\r\n"
        "\r\n"
        "<!DOCTYPE html>\n"
        f"<html lang='en'><head><meta charset='UTF-8'><title>{html.escape(title)}</title>\n"
        "<style>\n"
        "  body{font-family:Arial,sans-serif;max-width:720px;margin:40px auto;padding:0 20px;background:#f4f4f4}\n"
        "  h1{color:#333}\n"
        "  .box{background:#fff;border-radius:8px;padding:24px;box-shadow:0 2px 8px rgba(0,0,0,.1)}\n"
        "  input[type=file],input[type=text]{width:100%;padding:8px;margin:4px 0 12px;box-sizing:border-box}\n"
        "  input[type=submit]{background:#2980b9;color:#fff;border:none;padding:10px 22px;border-radius:4px;cursor:pointer}\n"
        "  input[type=submit]:hover{background:#1c6491}\n"
        "  .ok{color:#27ae60}.err{color:#e74c3c}\n"
        "  ul{padding-left:20px}\n"
        "  a{color:#2980b9}\n"
        "</style></head><body>\n"
        + body +
        "</body></html>\n"
    )

def upload_form(message='', error=False):
    css   = 'err' if error else 'ok'
    msg   = f"<p class='{css}'>{html.escape(message)}</p>" if message else ''
    files = _list_uploads()
    html_page("File Upload",
        "<div class='box'>\n"
        "<h1>Upload a File</h1>\n"
        + msg +
        "<form method='POST' enctype='multipart/form-data'>\n"
        "  <label>File:<br><input type='file' name='file' required></label>\n"
        "  <label>Description (optional):<br>"
        "    <input type='text' name='description' placeholder='...'></label>\n"
        "  <input type='submit' value='Upload'>\n"
        "</form>\n"
        "<hr><h2>Stored files</h2>\n"
        + files +
        "</div>\n"
    )

def _list_uploads():
    try:
        names = sorted(os.listdir(UPLOAD_DIR))
    except OSError:
        return "<p class='err'>Cannot read upload directory.</p>"
    if not names:
        return "<p><em>No files uploaded yet.</em></p>"
    items = ''.join(
        f"<li>{html.escape(n)} <small>({os.path.getsize(os.path.join(UPLOAD_DIR, n))} bytes)</small></li>\n"
        for n in names
    )
    return f"<ul>{items}</ul>\n"

def safe_filename(name, fallback='upload'):
    """Strip directory components and sanitise the filename."""
    name = os.path.basename(name.replace('\\', '/'))
    name = re.sub(r'[^\w.\-]', '_', name)
    return name or fallback

def unique_path(directory, filename):
    """Return a (path, filename) that does not already exist."""
    dest = os.path.join(directory, filename)
    if not os.path.exists(dest):
        return dest, filename
    base, ext = os.path.splitext(filename)
    filename  = f"{base}_{int(time.time())}{ext}"
    return os.path.join(directory, filename), filename


# ── Multipart parser (stdlib only, no 'cgi' module) ───────────────────────
def _extract_boundary(ct):
    m = re.search(r'boundary=([^\s;]+)', ct)
    if not m:
        return None
    return m.group(1).strip('"').encode()

def _parse_multipart(data, boundary):
    """
    Minimal multipart/form-data parser.
    Returns dict: field_name -> {'filename': str|None, 'data': bytes}
    """
    fields = {}
    delim  = b'--' + boundary
    parts  = data.split(delim)
    for part in parts[1:]:
        if part.startswith(b'--'):
            break                         # epilogue / closing delimiter
        sep = b'\r\n\r\n' if b'\r\n\r\n' in part else b'\n\n'
        if sep not in part:
            continue
        header_block, body = part.split(sep, 1)
        if body.endswith(b'\r\n'):
            body = body[:-2]
        headers = {}
        for line in header_block.split(b'\r\n'):
            if b':' in line:
                k, v = line.split(b':', 1)
                headers[k.strip().lower()] = v.strip()
        cd = headers.get(b'content-disposition', b'').decode('latin-1')
        name_m     = re.search(r'name="([^"]*)"',     cd)
        filename_m = re.search(r'filename="([^"]*)"', cd)
        if not name_m:
            continue
        field_name = name_m.group(1)
        filename   = filename_m.group(1) if filename_m else None
        if field_name not in fields:
            fields[field_name] = {'filename': filename, 'data': body}
    return fields


# ── GET: serve upload form ─────────────────────────────────────────────────
if METHOD == 'GET':
    upload_form()
    sys.exit(0)

# ── Method guard ───────────────────────────────────────────────────────────
if METHOD != 'POST':
    write(
        "Status: 405 Method Not Allowed\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "405 Method Not Allowed\n"
    )
    sys.exit(0)

# ── Read raw request body ──────────────────────────────────────────────────
raw_body = sys.stdin.buffer.read(CONTENT_LEN) if CONTENT_LEN > 0 else b''

# ── POST: multipart/form-data ──────────────────────────────────────────────
if 'multipart/form-data' in CONTENT_TYPE:
    boundary = _extract_boundary(CONTENT_TYPE)
    if not boundary:
        upload_form('Missing multipart boundary.', error=True)
        sys.exit(0)

    fields = _parse_multipart(raw_body, boundary)

    file_field = fields.get('file')
    if not file_field or not file_field.get('filename'):
        upload_form('No file selected or empty filename.', error=True)
        sys.exit(0)

    original  = safe_filename(file_field['filename'])
    dest_path, saved_name = unique_path(UPLOAD_DIR, original)

    with open(dest_path, 'wb') as fh:
        fh.write(file_field['data'])

    size = len(file_field['data'])
    desc = fields.get('description', {}).get('data', b'').decode('utf-8', errors='replace').strip()
    msg  = f"Saved '{saved_name}' ({size} bytes)."
    if desc:
        msg += f"  Description: {desc}"

    upload_form(msg)
    sys.exit(0)

# ── POST: raw body (octet-stream or anything else) ─────────────────────────
if raw_body:
    filename  = f"upload_{int(time.time())}.bin"
    dest_path = os.path.join(UPLOAD_DIR, filename)
    with open(dest_path, 'wb') as fh:
        fh.write(raw_body)
    write(
        "Content-Type: text/plain\r\n"
        "\r\n"
        f"Saved {len(raw_body)} bytes as '{filename}'\n"
    )
    sys.exit(0)

upload_form('No data received.', error=True)
