# Webserv

*This project has been created as part of the 42 curriculum by taguinal, badriano, jsamuel.*

## Description

Webserv is an HTTP/1.1 server implementation written in C++98. The project aims to provide a deep understanding of the HTTP protocol, network programming with TCP sockets, and non-blocking I/O architecture. The server is capable of serving static websites, handling file uploads, executing CGI scripts, and managing multiple virtual hosts simultaneously.

The primary goal is to build a robust, RFC-compliant web server that can handle real-world scenarios including concurrent connections, various HTTP methods (GET, POST, DELETE), and dynamic content generation through CGI. The server must remain non-blocking at all times and handle client disconnections gracefully without crashing under any circumstance.

## Instructions

### Compilation

The project uses a Makefile with standard rules. To compile:

```bash
make
```

This will compile the source files with the following flags:
```
c++ -Wall -Wextra -Werror -std=c++98
```

Other available Makefile rules:
- `make clean` - Remove object files
- `make fclean` - Remove object files and executable
- `make re` - Recompile everything

### Execution

```bash
./webserv [configuration_file]
```

If no configuration file is provided, a default path will be used.

Example:
```bash
./webserv config/default.conf
```

### Configuration File

The server uses a configuration file inspired by NGINX syntax. A basic configuration example:

```
server {
    listen 8080;
    server_name localhost;
    
    root /var/www/html;
    index index.html;
    
    client_max_body_size 10M;
    
    error_page 404 /error/404.html;
    
    location / {
        allow_methods GET POST;
    }
    
    location /upload {
        allow_methods POST DELETE;
        upload_store /var/www/uploads;
    }
    
    location /cgi-bin {
        allow_methods GET POST;
        cgi_pass .py /usr/bin/python3;
    }
}
```

### Testing

To test the server after launching:

```bash
# In another terminal
curl http://localhost:8080/
```

Or open a web browser and navigate to `http://localhost:8080/`

### Memory Leak Testing

```bash
valgrind --leak-check=full ./webserv config/default.conf
```

## Features

### Core Functionality

- HTTP/1.1 protocol implementation
- Non-blocking I/O using select/poll/kqueue/epoll
- Multiple virtual servers on different ports
- Configuration file parsing (NGINX-inspired syntax)

### HTTP Methods

- GET - Retrieve resources
- POST - Submit data and upload files
- DELETE - Remove resources

### Content Handling

- Serve static files (HTML, CSS, JavaScript, images)
- Automatic MIME type detection
- Directory listing (autoindex)
- Custom error pages
- HTTP redirections

### CGI Support

- Execute external scripts (Python, PHP, Bash, etc.)
- Proper environment variable setup
- Support for query strings and POST data
- Chunked request handling

### Request Processing

- Client body size limitation
- Multiple location blocks with specific rules
- Method filtering per location
- Root directory configuration per location

## Technical Choices

### I/O Multiplexing

The server implements non-blocking I/O using one of the following based on the operating system:
- `epoll()` on Linux
- `kqueue()` on macOS/BSD
- `poll()` or `select()` as fallback

The architecture ensures that all socket operations (accept, recv, send) are driven by a single multiplexing call, preventing any blocking behavior.

### Request Parsing

HTTP requests are parsed incrementally as data arrives, supporting:
- Streaming request body reception
- Chunked transfer encoding
- Header validation
- URI and query string separation

### Configuration Architecture

The configuration parser follows a state machine approach:
1. Parse server blocks
2. Parse location blocks within servers
3. Validate all directives
4. Build in-memory configuration tree

This allows for efficient routing and configuration lookup during request processing.

## Resources

### Protocol Specifications

- RFC 7230: HTTP/1.1 Message Syntax and Routing
- RFC 7231: HTTP/1.1 Semantics and Content
- RFC 3875: The Common Gateway Interface (CGI) Version 1.1

### Documentation and Tutorials

- NGINX Documentation (https://nginx.org/en/docs/)
- HTTP Made Really Easy (https://www.jmarshall.com/easy/http/)
- RFC 9112 - HTTP/1.1 (https://httpwg.org/specs/rfc9112.html)
- Fireship - HTTP in 100 Seconds (https://www.youtube.com/c/Fireship)
- Computerphile - How Does the Internet Work? (https://www.youtube.com/c/Computerphile)

### Tools Used

- Valgrind for memory leak detection
- curl for HTTP testing
- telnet for HTTP testing
- siege for test of the stress

### AI Usage

AI assistance was used for the following tasks:

1. **Configuration File Parsing**: AI helped generate initial parsing logic for NGINX-style configuration syntax and suggested efficient string manipulation approaches for directive extraction.

2. **HTTP Request Parser**: AI provided guidance on implementing a state machine for incremental HTTP parsing, particularly for handling chunked transfer encoding and multipart form data.

3. **Documentation**: AI assisted in generating code documentation comments and parts of this README structure, which were then manually reviewed and adjusted.

4. **Debugging Strategies**: AI suggested debugging approaches for non-blocking I/O issues and helped identify potential race conditions in the multiplexing loop.

5. **Test Case Generation**: AI helped create comprehensive test scenarios for edge cases in HTTP parsing and CGI execution.

All AI-generated code was carefully reviewed, tested, and modified to ensure correctness and compliance with project requirements. The core architecture and critical implementation decisions were made by the development team.
