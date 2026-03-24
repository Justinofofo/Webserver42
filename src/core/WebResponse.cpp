/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebResponse.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/28 07:22:57 by taguinal          #+#    #+#             */
/*   Updated: 2025/11/28 07:59:47 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/WebResponse.hpp"
#include "../headers/WebServer.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>

WebResponse::WebResponse(): connection(true), _root("./html"), _index("index.html"), _locationPath("/"), _autoindex(false), _statusCode(0), _serverRoot("./html"){}

WebResponse::~WebResponse(){}

WebResponse& WebResponse::operator=(const WebResponse& other){
	(void)other;
	return (*this);
}

WebResponse::WebResponse(const WebResponse& copy){
	(void)copy;
}

void	WebResponse::build(){};

void	WebResponse::send_chunk(int fd){
	(void)fd;
}

void  WebResponse::buildError(const int typeError, const std::string name){
  // Try config error page first, then fallback to default path
  std::string tmp;
  // for(std::map<int, std::string>::iterator it = _errorPages.begin(); it != _errorPages.end(); ++it) {
  //   std::cout << "Configured error page: " << it->first << " -> " << it->second << std::endl;
  // }
  // if (_errorPages.find(typeError) != _errorPages.end())
  //   std::cout << "Show Error Page: " << _errorPages.find(typeError)->second << std::endl;
  if (_errorPages.find(typeError) != _errorPages.end()) {
    std::string confPage = _errorPages.find(typeError)->second;
    // Config error pages are relative to server root
    tmp = _serverRoot;
    if (!tmp.empty() && tmp[tmp.size() - 1] == '/')
      tmp = tmp.substr(0, tmp.size() - 1);
    tmp += confPage;
  } else {
    tmp = "./html/error/" + intToString(typeError) + ".html";
  }
  std::ifstream file(tmp.c_str());
  std::stringstream buffer;

  if (!file.is_open()){
    body = "<h1 style='text-align: center'>Internal Error</h1>";
      response =
      "HTTP/1.1 501 Internal Error\r\n"
      "Server: WebServer/1.0.0\r\n"
      "Content-Type: text/html\r\n"
      "Content-Length: " + intToString((int)body.length()) + "\r\n"
      "Connection: close\r\n"
      "Accept-Ranges: bytes\r\n"
      "\r\n" + body;
    _statusCode = 501;
  }else{
    buffer << file.rdbuf();
    body = buffer.str();
    response =
      "HTTP/1.1 " + intToString(typeError) + " " + name + " \r\n"
      "Server: WebServer/1.0.0\r\n"
      "Content-Type: text/html\r\n"
      "Content-Length: " + intToString((int)body.length()) + "\r\n"
      "Connection: close\r\n"
      "Accept-Ranges: bytes\r\n"
      "\r\n" + body; 
    file.close();
    _statusCode = typeError;
  }
  connection = false;
  return ;
}

void  WebResponse::buildError405(const std::vector<std::string>& allowedMethods){
  std::string tmp = "./html/error/405.html";
  std::ifstream file(tmp.c_str());
  std::stringstream buffer;

  // Build Allow header value: "GET, POST, DELETE"
  std::string allow;
  for (size_t i = 0; i < allowedMethods.size(); i++) {
    if (i > 0) allow += ", ";
    allow += allowedMethods[i];
  }

  if (!file.is_open()){
    body = "<h1 style='text-align: center'>405 - Method Not Allowed</h1>";
  } else {
    buffer << file.rdbuf();
    body = buffer.str();
    file.close();
  }
  response =
    "HTTP/1.1 405 Method Not Allowed\r\n"
    "Server: WebServer/1.0.0\r\n"
    "Content-Type: text/html\r\n"
    "Content-Length: " + intToString((int)body.length()) + "\r\n"
    "Allow: " + allow + "\r\n"
    "Connection: close\r\n"
    "Accept-Ranges: bytes\r\n"
    "\r\n" + body;
  _statusCode = 405;
  connection = false;
  return ;
}

void  WebResponse::buildRedirect(int code, const std::string& url){
  // Status text based on code
  std::string statusText;
  if (code == 301) statusText = "Moved Permanently";
  else if (code == 302) statusText = "Found";
  else if (code == 303) statusText = "See Other";
  else if (code == 307) statusText = "Temporary Redirect";
  else if (code == 308) statusText = "Permanent Redirect";
  else statusText = "Redirect";

  body = "<html><head><title>" + intToString(code) + " " + statusText + "</title></head>"
         "<body><h1>" + statusText + "</h1>"
         "<p>The document has moved <a href=\"" + url + "\">here</a>.</p></body></html>";
  response =
    "HTTP/1.1 " + intToString(code) + " " + statusText + "\r\n"
    "Server: WebServer/1.0.0\r\n"
    "Location: " + url + "\r\n"
    "Content-Type: text/html\r\n"
    "Content-Length: " + intToString((int)body.length()) + "\r\n"
    "Connection: close\r\n"
    "\r\n" + body;
  _statusCode = code;
  connection = false;
}

void  WebResponse::buildDeleteResponse(){
  response =
    "HTTP/1.1 204 No Content\r\n"
    "Server: WebServer/1.0.0\r\n"
    "Connection: close\r\n"
    "\r\n";
  _statusCode = 204;
  connection = false;
}

void  WebResponse::setErrorPages(const std::map<int, std::string>& pages, const std::string& serverRoot){
  _errorPages = pages;
  _serverRoot = serverRoot;
}

bool  WebResponse::isResponseReady() const {
  return !response.empty();
}

void  WebResponse::buildResponse(const int typeResponse, const std::string name){
  std::string urlPath = req->path.substr(0, req->path.find("?"));
  std::string filePath = _resolvePath(urlPath);

  if (_isDirectory(filePath)) {
    std::string indexPath = filePath;
    if (indexPath[indexPath.size() - 1] != '/')
      indexPath += "/";
    indexPath += _index;
    std::ifstream indexFile(indexPath.c_str(), std::ios::in | std::ios::binary);
    if (indexFile.is_open()) {
      std::stringstream buffer;
      buffer << indexFile.rdbuf();
      body = buffer.str();
      indexFile.close();
      std::string contentType = _getMimeType(indexPath);
      if (req->headers.count("connection") && req->headers["connection"] == "keep-alive")
        connection = true;
      else
        connection = false;
      response =
        "HTTP/1.1 " + intToString(typeResponse) + " " + name + "\r\n"
        "Server: WebServer/1.0.0\r\n"
        "Content-Type: " + contentType + "\r\n"
        "Content-Length: " + intToString((int)body.length()) + "\r\n"
        "Connection: " + (connection ? "keep-alive" : "close") + "\r\n"
        "Accept-Ranges: bytes\r\n"
        "\r\n" + body;
      _statusCode = typeResponse;
      return;
    }
    // Sem index -> verificar autoindex
    if (_autoindex) {
      body = _buildAutoindexPage(filePath, urlPath);
      if (req->headers.count("connection") && req->headers["connection"] == "keep-alive")
        connection = true;
      else
        connection = false;
      response =
        "HTTP/1.1 200 OK\r\n"
        "Server: WebServer/1.0.0\r\n"
        "Content-Type: text/html\r\n"
        "Content-Length: " + intToString((int)body.length()) + "\r\n"
        "Connection: " + (connection ? "keep-alive" : "close") + "\r\n"
        "\r\n" + body;
      _statusCode = 200;
      return;
    }
    // autoindex off -> 403 Forbidden
    buildError(403, "Forbidden");
    return;
  }
  std::ifstream file(filePath.c_str(), std::ios::in | std::ios::binary);
  if (!file.is_open()){
    buildError(HTTP_NOT_FOUND, "Not Found");
    return ;
  }
  std::stringstream buffer;
  buffer << file.rdbuf();
  body = buffer.str();
  file.close();

  std::string contentType = _getMimeType(filePath);

  if (req->headers.count("connection") && req->headers["connection"] == "keep-alive")
    connection = true;
  else
    connection = false;

  response =
    "HTTP/1.1 " + intToString(typeResponse) + " " + name + "\r\n"
    "Server: WebServer/1.0.0\r\n"
    "Content-Type: " + contentType + "\r\n"
    "Content-Length: " + intToString((int)body.length()) + "\r\n"
    "Connection: " + (connection ? "keep-alive" : "close") + "\r\n"
    "Accept-Ranges: bytes\r\n"
    "\r\n" + body;
  _statusCode = typeResponse;
  return ;
}

bool WebResponse::_isDirectory(const std::string& path) const {
  struct stat st;
  if (stat(path.c_str(), &st) == 0)
    return S_ISDIR(st.st_mode);
  return false;
}

// static std::string padRight(const std::string& s, size_t width) {
//   if (s.size() >= width)
//     return s;
//   return s + std::string(width - s.size(), ' ');
// }

// static std::string _padLeft(const std::string& s, size_t width) {
//   if (s.size() >= width)
//     return s;
//   return std::string(width - s.size(), ' ') + s;
// }

std::string WebResponse::_buildAutoindexPage(const std::string& dirPath, const std::string& urlPath) const {
  std::string displayPath = urlPath;
  if (displayPath.empty() || displayPath[displayPath.size() - 1] != '/')
    displayPath += "/";

  // Recolher entradas do directorio
  std::vector<std::string> dirNames;
  std::vector<std::string> fileNames;
  std::map<std::string, struct stat> statMap;

  DIR* dir = opendir(dirPath.c_str());
  if (dir) {
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
      std::string name = entry->d_name;
      if (name == "." || name == "..")
        continue;
      std::string fullPath = dirPath;
      if (fullPath[fullPath.size() - 1] != '/')
        fullPath += "/";
      fullPath += name;
      struct stat st;
      if (stat(fullPath.c_str(), &st) == 0) {
        statMap[name] = st;
        if (S_ISDIR(st.st_mode))
          dirNames.push_back(name);
        else
          fileNames.push_back(name);
      }
    }
    closedir(dir);
  }
  std::sort(dirNames.begin(), dirNames.end());
  std::sort(fileNames.begin(), fileNames.end());
  std::string html;
  html += "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 3.2 Final//EN\">\n";
  html += "<html>\n<head>\n";
  html += "<title>Index of " + displayPath + "</title>\n";
  html += "</head>\n<body>\n";
  html += "<h1>Index of " + displayPath + "</h1>\n";
  html += "<table>\n";
  html += "<tr><th valign=\"top\"><img src=\"/icons/blank.gif\" alt=\"[ICO]\"></th>";
  html += "<th><a href=\"?C=N;O=D\">Name</a></th>";
  html += "<th><a href=\"?C=M;O=A\">Last modified</a></th>";
  html += "<th><a href=\"?C=S;O=A\">Size</a></th>";
  html += "<th><a href=\"?C=D;O=A\">Description</a></th></tr>\n";
  html += "<tr><th colspan=\"5\"><hr></th></tr>\n";

  if (displayPath != "/") {
    std::string parent = displayPath.substr(0, displayPath.size() - 1);
    size_t pos = parent.rfind('/');
    if (pos != std::string::npos)
      parent = parent.substr(0, pos + 1);
    else
      parent = "/";
    html += "<tr><td valign=\"top\"><img src=\"/icons/back.gif\" alt=\"[PARENTDIR]\"></td>";
    html += "<td><a href=\"" + parent + "\">Parent Directory</a></td>";
    html += "<td>&nbsp;</td><td align=\"right\">  - </td><td>&nbsp;</td></tr>\n";
  }

  for (size_t i = 0; i < dirNames.size(); i++) {
    std::string href = displayPath + dirNames[i] + "/";
    std::string dateStr = "&nbsp;";
    if (statMap.find(dirNames[i]) != statMap.end()) {
      char timeBuf[64];
      struct tm* tm = localtime(&statMap[dirNames[i]].st_mtime);
      strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", tm);
      dateStr = timeBuf;
    }
    html += "<tr><td valign=\"top\"><img src=\"/icons/folder.gif\" alt=\"[DIR]\"></td>";
    html += "<td><a href=\"" + href + "\">" + dirNames[i] + "/</a></td>";
    html += "<td align=\"right\">" + dateStr + "  </td>";
    html += "<td align=\"right\">  - </td><td>&nbsp;</td></tr>\n";
  }

  for (size_t i = 0; i < fileNames.size(); i++) {
    std::string href = displayPath + fileNames[i];
    std::string dateStr = "&nbsp;";
    std::string sizeStr = "-";
    if (statMap.find(fileNames[i]) != statMap.end()) {
      struct stat& st = statMap[fileNames[i]];
      char timeBuf[64];
      struct tm* tm = localtime(&st.st_mtime);
      strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", tm);
      dateStr = timeBuf;
      if (st.st_size < 1024)
        sizeStr = intToString(st.st_size);
      else if (st.st_size < 1048576) {
        long k = (st.st_size + 512) / 1024;
        if (k == 0) k = 1;
        sizeStr = intToString(k) + "K";
      } else if (st.st_size < 1073741824L) {
        long m = (st.st_size + 524288) / 1048576;
        if (m == 0) m = 1;
        sizeStr = intToString(m) + "M";
      } else {
        long g = (st.st_size + 536870912L) / 1073741824L;
        if (g == 0) g = 1;
        sizeStr = intToString(g) + "G";
      }
    }
    std::string ext = _getExtension(fileNames[i]);
    std::string icon = "/icons/unknown.gif";
    std::string alt = "[   ]";
    if (ext == "txt" || ext == "log" || ext == "conf" || ext == "cfg" || ext == "md") {
      icon = "/icons/text.gif"; alt = "[TXT]";
    } else if (ext == "html" || ext == "htm" || ext == "css" || ext == "js") {
      icon = "/icons/layout.gif"; alt = "[HTM]";
    } else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "gif" || ext == "bmp" || ext == "svg" || ext == "webp" || ext == "ico") {
      icon = "/icons/image2.gif"; alt = "[IMG]";
    } else if (ext == "zip" || ext == "gz" || ext == "tar" || ext == "bz2" || ext == "7z" || ext == "rar") {
      icon = "/icons/compressed.gif"; alt = "[ARC]";
    } else if (ext == "pdf") {
      icon = "/icons/pdf.gif"; alt = "[PDF]";
    } else if (ext == "mp3" || ext == "wav" || ext == "ogg" || ext == "flac") {
      icon = "/icons/sound2.gif"; alt = "[SND]";
    } else if (ext == "mp4" || ext == "avi" || ext == "mkv" || ext == "webm" || ext == "mov") {
      icon = "/icons/movie.gif"; alt = "[VID]";
    } else if (ext == "py" || ext == "sh" || ext == "c" || ext == "cpp" || ext == "h" || ext == "hpp" || ext == "java" || ext == "php") {
      icon = "/icons/script.gif"; alt = "[SCR]";
    }
    html += "<tr><td valign=\"top\"><img src=\"" + icon + "\" alt=\"" + alt + "\"></td>";
    html += "<td><a href=\"" + href + "\">" + fileNames[i] + "</a></td>";
    html += "<td align=\"right\">" + dateStr + "  </td>";
    html += "<td align=\"right\">" + sizeStr + " </td><td>&nbsp;</td></tr>\n";
  }

  html += "<tr><th colspan=\"5\"><hr></th></tr>\n";
  html += "</table>\n";
  html += "<address>WebServer/1.0.0 Server at localhost</address>\n";
  html += "</body></html>\n";
  return html;
}

bool WebResponse::getCon(){
  return (connection);
}


void  WebResponse::buildCGIResponse(const std::string& rawResponse, int statusCode){
  response = rawResponse;
  _statusCode = statusCode;
  if (req->headers.count("connection") && req->headers["connection"] == "keep-alive")
    connection = true;
  else
    connection = false;
}

void  WebResponse::sendResponse(int fd){
  if (response.empty())
    return;
  ssize_t sent = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
  if (sent > 0) {
    response.erase(0, sent);
  }
  if (response.empty()) {
    req->clear();
  }
}

int WebResponse::getStatusCode() const {
  return _statusCode;
}

size_t WebResponse::getResponseSize() const {
  return response.size();
}

/*
void  WebResponse::buildResponse(int fd){
  body = "<h1 style='text-align: center'>Welcome in Webserver</h1>";
  response =
        "HTTP/1.1 200 OK\r\n"
        "Server: WebServer/1.0.0\r\n"
        "Content-Type: text/html\r\n"
        "Content-Length: " + intToString(body.length()) + "\r\n"
        "Connection: close\r\n"
        "Accept-Ranges: bytes\r\n"
        "\r\n" + body;
  (void)fd;
}*/

void  WebResponse::setRequest(WebRequest& req){
  this->req = &req;
}

void  WebResponse::setRoot(const std::string& root){
  this->_root = root;
}

void  WebResponse::setIndex(const std::string& index){
  this->_index = index;
}

void  WebResponse::setLocationPath(const std::string& path){
  this->_locationPath = path;
}

void  WebResponse::setAutoindex(bool value){
  this->_autoindex = value;
}


std::string WebResponse::_resolvePath(const std::string& urlPath) const {
  std::string filePath = _root;

  if (!filePath.empty() && filePath[filePath.size() - 1] == '/')
    filePath = filePath.substr(0, filePath.size() - 1);

  if (urlPath.empty() || urlPath == "/") {
    return filePath;
  }

  // Se a location tem um path (ex: /cgi-bin, /files) e tem root proprio,
  // remover o prefixo da location do URL.
  std::string relativePath = urlPath;
  if (_locationPath != "/" && urlPath.find(_locationPath) == 0) {
    relativePath = urlPath.substr(_locationPath.size());
    if (relativePath.empty())
      relativePath = "/";
  }

  filePath += relativePath;
  if (filePath.size() > 1 && filePath[filePath.size() - 1] == '/')
    filePath = filePath.substr(0, filePath.size() - 1);

  return filePath;
}

//===================== MIME TYPE ==============================

std::string WebResponse::_getExtension(const std::string& path) const {
  size_t dot = path.rfind('.');
  size_t slash = path.rfind('/');

  // Garantir que o ponto está depois da última barra
  if (dot == std::string::npos)
    return "";
  if (slash != std::string::npos && dot < slash)
    return "";
  return path.substr(dot + 1);
}

std::string WebResponse::_getMimeType(const std::string& path) const {
  std::string ext = _getExtension(path);

  if (ext.empty())
    return "text/plain";

  // Tipos mais comuns
  if (ext == "html" || ext == "htm")  return "text/html";
  if (ext == "css")                   return "text/css";
  if (ext == "js")                    return "application/javascript";
  if (ext == "json")                  return "application/json";
  if (ext == "xml")                   return "text/xml";
  if (ext == "txt")                   return "text/plain";

  // Imagens
  if (ext == "png")                   return "image/png";
  if (ext == "jpg" || ext == "jpeg")  return "image/jpeg";
  if (ext == "gif")                   return "image/gif";
  if (ext == "svg")                   return "image/svg+xml";
  if (ext == "ico")                   return "image/x-icon";
  if (ext == "webp")                  return "image/webp";
  if (ext == "bmp")                   return "image/x-ms-bmp";
  if (ext == "avif")                  return "image/avif";

  // Fontes
  if (ext == "woff")                  return "font/woff";
  if (ext == "woff2")                 return "font/woff2";

  // Documentos
  if (ext == "pdf")                   return "application/pdf";
  if (ext == "zip")                   return "application/zip";

  // Media
  if (ext == "mp3")                   return "audio/mpeg";
  if (ext == "mp4")                   return "video/mp4";
  if (ext == "webm")                  return "video/webm";
  if (ext == "ogg")                   return "audio/ogg";

  return "text/plain";
}
