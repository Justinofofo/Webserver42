/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CGIHandler.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:28:56 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:28:57 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include <string>
#include <vector>
#include <map>

struct Request {
    std::string method;
    std::string uri;
    std::string queryString;
    std::string body;
    std::string bodyFilePath;
    std::map<std::string, std::string> headers;
    
    std::string getHeader(const std::string& key) const {
        std::map<std::string, std::string>::const_iterator it = headers.find(key);
        return (it != headers.end()) ? it->second : "";
    }
};

struct Response {
    int statusCode;
    std::string statusMessage;
    std::map<std::string, std::string> headers;
    std::string body;
    
    Response() : statusCode(200), statusMessage("OK") {}
    Response(int code, const std::string& msg = "") : statusCode(code), statusMessage(msg) {}
};

class CGIHandler {
private:
    std::string _scriptPath;
    std::string _interpreter;
    std::string _serverName;
    int _serverPort;
    std::string _clientIP;
    
    std::string extractStatusLine(const std::string& headers, int& statusCode);
    std::string getFileExtension(const std::string& path);
    std::string getDirectory(const std::string& path);
    std::string toString(int num);
    std::string toUpper(const std::string& str);
    
public:
    CGIHandler(const std::string& scriptPath,
               const std::string& interpreter,
               const std::string& serverName = "localhost",
               int serverPort = 8080,
               const std::string& clientIP = "127.0.0.1");
    
    ~CGIHandler();
    
    Response execute(const Request& req);
    std::vector<std::string> buildEnvironment(const Request& req);
    Response parseCGIOutput(const std::string& output);
    
    static bool isCGIRequest(const std::string& uri, const std::string& extension);
    
    static std::string getInterpreter(const std::string& extension);
};

#endif