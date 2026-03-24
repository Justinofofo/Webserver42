/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebRequest.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/28 01:35:11 by taguinal          #+#    #+#             */
/*   Updated: 2025/12/17 13:37:22 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/WebServer.hpp"
#include <fcntl.h>
#include <cstdio>


WebRequest::WebRequest():method(0), waitEnd(false), typeRequest(0), complet(0){
  lengthC = 0;
}

WebRequest::~WebRequest(){
  cleanupTmpFile();
}

WebRequest::WebRequest(const WebRequest& copy){
	(void)copy;
  method = copy.method;
  complet = copy.complet;
  typeRequest = copy.typeRequest;
}

WebRequest& WebRequest::operator=(const WebRequest& other){
	(void)other;
	return (*this);
}

void  WebRequest::clear(){
  method = 0;
  path = "";
  headers.clear();
  body.erase();
  lengthC = 0;
  waitEnd = false;
  buffer_read.erase();
  bodyC.erase();
  typeRequest = 0;
  complet = 0;
  cleanupTmpFile();
}

std::string	caseInsensitive(std::string& req){
	std::string	s;

	for (std::string::iterator it = req.begin(); it != req.end(); it++){
		char c = static_cast<char>(std::tolower(static_cast<unsigned char>(*it)));
		s.push_back(c);
	}
	return (s);
}

int	WebRequest::findMethod(const std::string& req){
  const char *str = req.c_str();
  while (*str){
    if (!isalpha(*str) || *str < 65 || *str > 90)
      return (HTTP_BAD_REQUEST);
    str++;
  }
  if (req == "GET")
    return (GET);
  else if (req == "DELETE")
    return (DELETE);
  else if (req == "POST")
    return (POST);
  return (0);
}

//funsao que verifica o headers

int WebRequest::host() {
  std::string tmp = findHeader(buffer_read, "host");
  if (tmp.empty())
    return (HTTP_BAD_REQUEST);
  if (tmp[0] == ':')
    return (HTTP_BAD_REQUEST);
  return (1);
}

int WebRequest::getTypeRequest(){
  return (typeRequest);
}

//headers que devem seguir os padroes

int checksNumber(const std::string& num){
  for (size_t i = 0; i < num.size(); i++){
    if (!std::isdigit(num[i]))
      return (0);
  }
  return (1);
}

int  WebRequest::headersRequired(std::string line){
  std::string tmp = findHeader(line, "content-length");
  if (!tmp.empty()) {
    if (split(tmp, ' ').size() != 1){
      this->complet = HTTP_BAD_REQUEST;
      return (HTTP_BAD_REQUEST);
    }
    if (!checksNumber(tmp)){
      this->complet = HTTP_BAD_REQUEST;
      return (HTTP_BAD_REQUEST);
    }
    //Adicionar condicao do Max Body Size
    headers["content-length"] = tmp;
    typeRequest = LENGTH;
  }
  tmp = findHeader(line, "transfer-encoding");
  if (!tmp.empty()) {
    if ("chunked" != caseInsensitive(tmp)) {
      std::cout << "Teste: " << tmp << std::endl;
      this->complet = HTTP_NOT_IMPLEMENTED;
      return(HTTP_NOT_IMPLEMENTED);
    }
    headers["transfer-encoding"] = tmp;
    typeRequest = CHUNKED;
  }
  tmp = findHeader(line, "connection");
  if (!tmp.empty()){
    std::string lowerTmp = caseInsensitive(tmp);
    if (lowerTmp == "close")
      headers["connection"] = "close";
    else
      headers["connection"] = "keep-alive";
  }
  tmp = findHeader(line, "content-type");
  if (!tmp.empty()){
    headers["content-type"] = tmp;
  }
  return (1);
}

std::string  getNameHeader(std::string line){
  std::string name;
  size_t del;

  del = line.find(':');
  if (del == std::string::npos)
    return (line);
  name = line.substr(0, del);
  return (caseInsensitive(name));
}

void  WebRequest::setHeaders(std::string line){
  std::string name = getNameHeader(line);
  if (headers[name].empty())
    headers[name] = findHeader(line, name);
}

int	WebRequest::parse(const std::string& line){
  setHeaders(line);
  return (0);
}

std::string	WebRequest::findHeader(std::string& req, const std::string& found){
	size_t i = caseInsensitive(req).find(found);
	if (i == std::string::npos)
		return ("");
	i = req.find(':', i);
  if (i == std::string::npos)
    return ("");
  i++;
	std::string tmp = req.substr(req.find_first_not_of(" ", i));
	tmp = tmp.substr(0, tmp.find("\r"));
	return (tmp);
}

//isComplet - checks than request to be complet - return (1: Y; 0: N ; -1: Error)
int	WebRequest::isComplet(){
  return (complet);
}

size_t WebRequest::getLength(){
  std::stringstream ss(headers["content-length"]);
  size_t num;
  if (ss.fail())
    return (0);
  ss >> num;
  return (num);
}

int WebRequest::getMethod(){
  return (method);
}

//Verifica se o headers estao completo, talvez falte mais verificacao
bool	WebRequest::checkHeader(const std::string& req){
  if (!method){
    std::vector<std::string> v = split(req, ' ');
    if (v.size() != 3)
      return (false);
    // Format timestamp: [DD/Mon/YYYY HH:MM:SS]
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char timebuf[64];
    strftime(timebuf, sizeof(timebuf), "%d/%b/%Y %H:%M:%S", t);

    std::cout << "127.0.0.1 - - [" << timebuf << "] " << v[0] <<  "  " << v[1] << "  " << v[2] << std::endl;
    if (v[1][0] != '/')
      return (false);
    // Check HTTP version first
    if (v[2] != "HTTP/1.1\r") {
      // Check if it's a valid HTTP version format but wrong version
      if (v[2].find("HTTP/") == 0) {
        this->complet = HTTP_VERSION_NOT_SUPPORTED;
        return (false);
      }
      return (false);
    }
    // Check method
    if (findMethod(v[0]) == HTTP_BAD_REQUEST) {
      this->complet = HTTP_BAD_REQUEST;
      return (false);
    }
   if (!findMethod(v[0])) {
      this->complet = HTTP_NOT_IMPLEMENTED;
      return (false);
    }
    method = findMethod(v[0]);
    path = v[1];
 //   std::cout << "Path::::: " << path << std::endl;
  } else {
    std::string tmp = split(req, ':')[0];
    if (split(req, ':').size() > 1){
      if (tmp.find(' ') != std::string::npos)
        return (false);
    }
    else{
      if (req.find(' ') != std::string::npos)
        return (false);
    }
    this->headersRequired(req);
    this->parse(req);
  }
  return (true);
}

std::string WebRequest::extrairLinha(std::string& texto) {
  std::string linha;
  size_t pos = texto.find('\n');
  if (pos != std::string::npos) {
    linha = texto.substr(0, pos);
    texto.erase(0, pos + 1);
  } else {
    return ("");
  } 
  return (linha);
}

std::string WebRequest::popNextLine(std::string& buffer) {
    std::string::size_type pos = buffer.find("\r\n");
    if (pos == std::string::npos){
        return ("");
    }
    std::string line = buffer.substr(0, pos + 1);
    buffer.erase(0, pos + 1);
    return (line);
}

bool hexToInt(const std::string& hexString, size_t& result) {
    std::stringstream ss;
    ss << std::hex << hexString;
    
    if (ss >> result) {
        return (true);  // Conversão bem-sucedida
    }
    return (false);
}

bool validateChunkCRLF(const std::string& buffer, size_t& expectedBytes) {
    size_t requiredSize = expectedBytes + 2;  // dados + \r\n

    // Caso 1: Buffer incompleto
    if (buffer.size() < requiredSize) {
        // Calcula quantos bytes faltam para completar
        expectedBytes = requiredSize - buffer.size();
        return true;  // Apenas incompleto, não é erro
    }

    // Caso 2: Buffer completo - valida CRLF
    if (buffer.size() == requiredSize) { 
      expectedBytes = 0;  // Completo, não falta nada
        return true;
    }

    // Caso 3: CRLF inválido (erro de protocolo)
    expectedBytes = 0;
    return false;
}

void  WebRequest::RequestBodyC(int fd){
  char	bufferr[1024];
  std::string tmp;

  ssize_t	size = recv(fd, bufferr, sizeof(bufferr), MSG_NOSIGNAL);
  if (size == 0){
    complet = HTTP_BAD_REQUEST;
    return ;
  }
  if (size != -1)
    buffer.append(bufferr, size);
  while (true){
    tmp = popNextLine(buffer);
    if (waitEnd){
      if (tmp.size() == 2 && (int)(unsigned char)tmp[0] == 10 && (int)(unsigned char)tmp[1] == 13){ 
        complet = CHUNKED;
        writeBodyToTmpFile();
        return ;
      }else{
        complet = HTTP_BAD_REQUEST;
        return ;
      }
    }
    if (tmp.empty()){
      return ;
    }
    if (lengthC == 0){
      if (!hexToInt(tmp, lengthC)){
        complet = HTTP_BAD_REQUEST;
        return ;
      }
      if (lengthC == 0)
        waitEnd = true;
    }
    else if (lengthC != 0){
      if (!validateChunkCRLF(tmp, lengthC)){
        complet = HTTP_BAD_REQUEST;
        return ;
      }
      if (tmp.size() == 2 && tmp[0] != '\r' && tmp[1] != '\n')
        tmp = tmp.erase((tmp.size() - 2));
      bodyC.append(tmp);
    }
  }
}


void  WebRequest::RequestBodyP(int fd){
  char bufferr[1024];
  if (getMethod() == POST && getTypeRequest() == LENGTH){
    // Mover dados restantes do buffer para o body
    if (!buffer.empty()){
      body.append(buffer);
      buffer.erase();
    }
    // Loop para drenar o buffer do socket (necessario com EPOLLET)
    while (body.size() < getLength()) {
      ssize_t	size = recv(fd, bufferr, sizeof(bufferr), MSG_NOSIGNAL);
      if (size == 0) {
        complet = -42;
        return ;
      }
      if (size < 0)
        return ; // Sem mais dados, esperar proximo evento epoll
      body.append(bufferr, size);
    }
    if (body.size() >= getLength()){
      buffer = body.substr(getLength());
      body.erase(getLength());
      complet = LENGTH;
      writeBodyToTmpFile();
    }
  }
}

bool  WebRequest::checksBody(){
  if (getMethod() == POST){
    if (headers["content-length"].empty() && headers["transfer-encoding"].empty())
      return (false);
  }
    if (!headers["content-length"].empty() && !headers["transfer-encoding"].empty())
      return (false);
  return (true);
}

//funsao que le a requisicao
void	WebRequest::request(int fd){
  char	bufferr[1024];
  std::string tmp;

  ssize_t	size = recv(fd, bufferr, sizeof(bufferr), MSG_NOSIGNAL);
  if (size <= 0){
    complet = -42;
    return ;
  }
  size_read += size; 
  buffer.append(bufferr, size);
  while (true) {
    tmp = extrairLinha(buffer);
    if (tmp.empty())
      break ;
    if (this->buffer_read.empty() && tmp == "\r")
      return ;
    {
      this->buffer_read.append(tmp);
      this->head.push_back(tmp);
      if (!this->buffer_read.empty() && tmp == "\r"){
        this->complet = HTTP_OK;
        if (getTypeRequest() == LENGTH){
          if (!buffer.empty()){
            body.append(buffer);
            buffer.erase();
          }
        }
        return ;
      }
      if (!this->buffer_read.empty() && !tmp.empty()){
        if (!checkHeader(tmp)){
          // Only set 400 if checkHeader didn't already set a specific error (501, 505)
          if (this->complet == 0)
            this->complet = HTTP_BAD_REQUEST;
          return ;
        }
      }
    }
  }
}

bool WebRequest::isCGIRequest() const {
    if (path.length() < 3)
        return false;
    
    size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos)
        return false;
    
    size_t queryPos = path.find('?');
    std::string ext;
    if (queryPos != std::string::npos && queryPos > dotPos)
        ext = path.substr(dotPos, queryPos - dotPos);
    else
        ext = path.substr(dotPos);
    
    return (ext == ".py" || ext == ".php" || ext == ".sh" || ext == ".pl");
}

std::string WebRequest::getCGIInterpreter() const {
    size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos)
        return "";
    
    size_t queryPos = path.find('?');
    std::string ext;
    if (queryPos != std::string::npos && queryPos > dotPos)
        ext = path.substr(dotPos, queryPos - dotPos);
    else
        ext = path.substr(dotPos);
    
    if (ext == ".py") return "/usr/bin/python3";
    if (ext == ".php") return "/usr/bin/php-cgi";
    if (ext == ".sh") return "/bin/sh";
    if (ext == ".pl") return "/usr/bin/perl";
    
    return "";
}

std::string WebRequest::getQueryString() const {
    size_t qpos = path.find('?');
    if (qpos == std::string::npos)
        return "";
    return path.substr(qpos + 1);
}

std::string WebRequest::getMethodString() const {
    if (method == GET) return "GET";
    if (method == POST) return "POST";
    if (method == DELETE) return "DELETE";
    return "GET";
}

std::string WebRequest::getBody() const {
    return bodyC.empty() ? body : bodyC;
}

void WebRequest::writeBodyToTmpFile() {
    static int counter = 0;
    if (!bodyTmpFilePath.empty())
        return;

    std::string content = getBody();
    if (content.empty())
        return;

    std::ostringstream oss;
    oss << "/tmp/webserv_body_" << getpid() << "_" << counter++;
    std::string tmpPath = oss.str();

    int tmpFd = open(tmpPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (tmpFd < 0)
        return;

    bodyTmpFilePath = tmpPath;

    const char* data = content.c_str();
    size_t total = content.size();
    size_t written = 0;
    while (written < total) {
        ssize_t n = write(tmpFd, data + written, total - written);
        if (n < 0) {
            close(tmpFd);
            unlink(tmpPath.c_str());
            bodyTmpFilePath.clear();
            return;
        }
        written += n;
    }
    close(tmpFd);
}

std::string WebRequest::getBodyFilePath() const {
    return bodyTmpFilePath;
}

void WebRequest::cleanupTmpFile() {
    if (!bodyTmpFilePath.empty()) {
        unlink(bodyTmpFilePath.c_str());
        bodyTmpFilePath.clear();
    }
}

