/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CGIHandler.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:28:49 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:28:51 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "CGIHandler.hpp"
#include "CGIExecutor.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <sys/stat.h>

CGIHandler::CGIHandler(const std::string& scriptPath,
                       const std::string& interpreter,
                       const std::string& serverName,
                       int serverPort,
                       const std::string& clientIP)
    : _scriptPath(scriptPath), _interpreter(interpreter),
      _serverName(serverName), _serverPort(serverPort), _clientIP(clientIP) {
}

CGIHandler::~CGIHandler() {
}

std::string CGIHandler::toString(int num) {
    std::ostringstream oss;
    oss << num;
    return oss.str();
}

std::string CGIHandler::toUpper(const std::string& str) {
    std::string result = str;
    for (size_t i = 0; i < result.length(); ++i)
        result[i] = std::toupper(result[i]);
    return result;
}


std::string CGIHandler::getFileExtension(const std::string& path) {
    size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos)
        return "";
    return path.substr(dotPos);
}

std::string CGIHandler::getDirectory(const std::string& path) {
    size_t slashPos = path.find_last_of('/');
    if (slashPos == std::string::npos)
        return ".";
    return path.substr(0, slashPos);
}


std::vector<std::string> CGIHandler::buildEnvironment(const Request& req) {
    std::vector<std::string> env;
    
    env.push_back("REQUEST_METHOD=" + req.method);
    env.push_back("SCRIPT_FILENAME=" + _scriptPath);
    env.push_back("SCRIPT_NAME=" + req.uri);
    env.push_back("QUERY_STRING=" + req.queryString);
    env.push_back("SERVER_PROTOCOL=HTTP/1.1");
    env.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env.push_back("REDIRECT_STATUS=200"); // Required by PHP-CGI
    env.push_back("SERVER_SOFTWARE=webserv/1.0");
    
    env.push_back("SERVER_NAME=" + _serverName);
    env.push_back("SERVER_PORT=" + toString(_serverPort));
    env.push_back("REMOTE_ADDR=" + _clientIP);
    env.push_back("REMOTE_HOST=" + _clientIP);
    
    std::string contentType = req.getHeader("content-type");
    if (!contentType.empty())
        env.push_back("CONTENT_TYPE=" + contentType);
    
    std::string contentLen = req.getHeader("content-length");
    if (!req.body.empty())
        env.push_back("CONTENT_LENGTH=" + toString(req.body.length()));
    else if (!req.bodyFilePath.empty()) {
        struct stat st;
        if (stat(req.bodyFilePath.c_str(), &st) == 0)
            env.push_back("CONTENT_LENGTH=" + toString(st.st_size));
    } else if (!contentLen.empty())
        env.push_back("CONTENT_LENGTH=" + contentLen);
    
    size_t scriptNameEnd = req.uri.find_last_of('.');
    if (scriptNameEnd != std::string::npos) {
        size_t pathInfoStart = req.uri.find('/', scriptNameEnd);
        if (pathInfoStart != std::string::npos) {
            std::string pathInfo = req.uri.substr(pathInfoStart);
            env.push_back("PATH_INFO=" + pathInfo);
        }
    }
    
    for (std::map<std::string, std::string>::const_iterator it = req.headers.begin();
         it != req.headers.end(); ++it) {
        std::string key = "HTTP_" + toUpper(it->first);
        for (size_t i = 0; i < key.length(); ++i) {
            if (key[i] == '-')
                key[i] = '_';
        }
        env.push_back(key + "=" + it->second);
    }
    
    return env;
}

std::string CGIHandler::extractStatusLine(const std::string& headers, int& statusCode) {
    size_t statusPos = headers.find("Status:");
    if (statusPos == std::string::npos) {
        statusCode = 200;
        return "OK";
    }
    
    size_t lineEnd = headers.find('\n', statusPos);
    std::string statusLine = headers.substr(statusPos + 7, lineEnd - statusPos - 7);
    
    size_t start = statusLine.find_first_not_of(" \t\r");
    size_t end = statusLine.find_last_not_of(" \t\r");
    if (start != std::string::npos)
        statusLine = statusLine.substr(start, end - start + 1);
    
    std::istringstream iss(statusLine);
    iss >> statusCode;
    
    std::string message;
    std::getline(iss, message);
    if (!message.empty() && message[0] == ' ')
        message = message.substr(1);
    
    return message.empty() ? "OK" : message;
}


Response CGIHandler::parseCGIOutput(const std::string& output) {
    Response resp;
    
    size_t headerEnd = output.find("\r\n\r\n");
    bool useCRLF = true;
    if (headerEnd == std::string::npos) {
        headerEnd = output.find("\n\n");
        useCRLF = false;
    }
    
    if (headerEnd == std::string::npos) {
        resp.statusCode = 200;
        resp.statusMessage = "OK";
        resp.body = output;
        resp.headers["Content-Type"] = "text/html";
        return resp;
    }
    
    std::string headersStr = output.substr(0, headerEnd);
    std::string body = output.substr(headerEnd + (useCRLF ? 4 : 2));
    
    std::istringstream headerStream(headersStr);
    std::string line;
    
    while (std::getline(headerStream, line)) {
        if (!line.empty() && line[line.length() - 1] == '\r')
            line = line.substr(0, line.length() - 1);
        
        if (line.empty())
            continue;
        
        size_t colonPos = line.find(':');
        if (colonPos == std::string::npos)
            continue;
        
        std::string key = line.substr(0, colonPos);
        std::string value = line.substr(colonPos + 1);
        
        size_t start = value.find_first_not_of(" \t");
        if (start != std::string::npos)
            value = value.substr(start);
        
        resp.headers[key] = value;
    }
    
    resp.statusMessage = extractStatusLine(headersStr, resp.statusCode);
    
    resp.headers.erase("Status");
    
    resp.body = body;
    
    if (resp.headers.find("Content-Type") == resp.headers.end())
        resp.headers["Content-Type"] = "text/html";
    
    return resp;
}

Response CGIHandler::execute(const Request& req) {
    try {
        std::vector<std::string> env = buildEnvironment(req);
        
        CGIExecutor executor(_scriptPath, _interpreter, env);
        executor.execute(req.bodyFilePath);
        
        if (req.bodyFilePath.empty()) {
            // No temp file: use pipe to write body
            if (!req.body.empty())
                executor.writeBody(req.body);
            else
                executor.writeBody("");
        }
        
        std::string output = executor.readOutput(30);
        
        int exitCode = executor.waitForChild();
        if (exitCode != 0) {
            Response errResp(500, "Internal Server Error");
            errResp.body = "CGI script failed (exit code " + toString(exitCode) + ")";
            return errResp;
        }

        if (output.empty()) {
            Response errResp(500, "Internal Server Error");
            errResp.body = "CGI script produced no output";
            return errResp;
        }

        return parseCGIOutput(output);
        
    } catch (const std::exception& e) {
        Response errResp(500, "Internal Server Error");
        errResp.body = std::string("CGI execution error: ") + e.what();
        return errResp;
    }
}


bool CGIHandler::isCGIRequest(const std::string& uri, const std::string& extension) {
    if (uri.length() < extension.length())
        return false;
    
    return uri.compare(uri.length() - extension.length(), extension.length(), extension) == 0;
}

std::string CGIHandler::getInterpreter(const std::string& extension) {
    if (extension == ".py")
        return "/usr/bin/python3";
    if (extension == ".php")
        return "/usr/bin/php-cgi";
    if (extension == ".sh")
        return "/bin/sh";
    if (extension == ".pl")
        return "/usr/bin/perl";
    
    return ""; 
}
