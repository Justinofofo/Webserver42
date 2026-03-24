/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebServer.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 17:11:25 by taguinal          #+#    #+#             */
/*   Updated: 2026/03/12 17:30:26 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/WebServer.hpp"
#include "../cgi/CGIHandler.hpp"
#include "../cgi/CGIExecutor.hpp"
#include <fcntl.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/stat.h>

void	WebServer::init(std::vector<ServerConfig> server)
{
	bool status = true;
	int opt = 1;

	for (int i = 0; i < static_cast<int>(server.size()); i++){
		server[i].setFd(socket(AF_INET, SOCK_STREAM, 0)); 
		status = true;
		if (server[i].getFd() < 0){
			error();
      server[i].setStatus(false);
			status = server[i].getStatus();
		}
		if (status && setsockopt(server[i].getFd(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
			error();
			server[i].setStatus(false);
			close(server[i].getFd());
		}
		if (status){
      sockaddr_in addr;
			std::memset(&addr, 0, sizeof(addr));
			addr.sin_family = AF_INET;
			addr.sin_addr.s_addr = INADDR_ANY;
      for (size_t p = 0; p < server[i].getPorts().size(); p++)
			  addr.sin_port = htons(server[i].getPorts()[p]);
			if (bind(server[i].getFd(), (sockaddr*)&addr, sizeof(addr)) < 0){
				error();
        server[i].setStatus(false);
			  status = server[i].getStatus();
				close(server[i].getFd());
			}
			if (status && listen(server[i].getFd(), BACKLOG) < 0){
				error();
				server[i].setStatus(false);
				close(server[i].getFd());
			}
			if (server[i].getStatus())
				this->addServer(server[i]);
		}
	}
}

bool	WebServer::isServerFd(int fd) {
	return (servers.find(fd) != servers.end());
}

void WebServer::enable_write(int fd) {
  struct epoll_event ev;
  ev.events = EPOLLIN | EPOLLOUT | EPOLLET;  // ← Mantenha EPOLLIN se quiser lidar com pipelining ou keep-alive
  ev.data.fd = fd;  // ou ev.data.ptr = conn;
  epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &ev);
}

void WebServer::disable_write(int fd) {
  struct epoll_event ev;
  ev.events = EPOLLIN | EPOLLET;
  ev.data.fd = fd;
  epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &ev);
}

void WebServer::addServer(const ServerConfig& server) {
    servers.insert(std::pair<int, ServerConfig>(server.getFd(), server));
    std::cout << "\033[1;32mServing HTTP on 0.0.0.0 port " << server.getPorts()[0]
              << "\033[0m (\033[4;36mhttp://0.0.0.0:" << server.getPorts()[0] << "/\033[0m) ..." << std::endl;
}

void	WebServer::addClient(int fd, int server_fd) {
	ConnectClient client;
	client.server_fd = server_fd;
	client.last_activity = time(NULL);
	// Extract client IP via getpeername
	struct sockaddr_in addr;
	socklen_t addr_len = sizeof(addr);
	if (getpeername(fd, (struct sockaddr*)&addr, &addr_len) == 0) {
		char ip[INET_ADDRSTRLEN];
		inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));
		client.client_ip = ip;
	} else {
		client.client_ip = "0.0.0.0";
	}
	clients.insert(std::pair<int, ConnectClient>(fd, client));
  clients[fd].response.setRequest(clients[fd].request);
  clients[fd].response.setErrorPages(servers[server_fd].getErrorPages(), servers[server_fd].getRoot());
}

void	WebServer::cleanupCGI(int fd) {
  if (clients.find(fd) == clients.end() || !clients[fd].cgi_running)
    return;
  int pipe_fd = clients[fd].cgi_pipe_fd;
  if (pipe_fd >= 0) {
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, pipe_fd, NULL);
    close(pipe_fd);
    cgi_to_client.erase(pipe_fd);
  }
  if (clients[fd].cgi_pid > 0) {
    kill(clients[fd].cgi_pid, SIGKILL);
    waitpid(clients[fd].cgi_pid, NULL, 0);
    clients[fd].cgi_pid = -1;
  }
  clients[fd].cgi_running = false;
  clients[fd].cgi_pipe_fd = -1;
  clients[fd].cgi_output.clear();
}

void	WebServer::disconnect(int fd){
  // Clean up CGI state if client had a running CGI
  cleanupCGI(fd);
  if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL) == -1)
    std::cerr << "EPOLL_CTL_DEL error\n";
  clients[fd].request.clear();
	clients.erase(fd);
  close(fd);
}

void WebServer::setEpool(int epoll_fd){
  this->epoll_fd = epoll_fd;
}

void	WebServer::receive(int fd){
  clients[fd].last_activity = time(NULL);

  // If an error response is pending (e.g. 413), drain the socket without processing.
  // This prevents re-triggering the error and avoids TCP RST on close.
  if (clients[fd].error_pending) {
    char drain[4096];
    ssize_t n;
    while ((n = recv(fd, drain, sizeof(drain), 0)) > 0) {}
    // EOF: browser finished sending, safe to close now
    if (n == 0) {
      disconnect(fd);
    }
    return;
  }

  try {
    if (!clients[fd].request.isComplet())
      clients[fd].request.request(fd);
    if (clients[fd].request.isComplet() == HTTP_OK) {
      if (!clients[fd].request.checksBody()) {
        // POST without Content-Length or Transfer-Encoding
        if (clients[fd].request.getMethod() == POST)
          clients[fd].response.buildError(HTTP_LENGTH_REQUIRED, "Length Required");
        else
          clients[fd].response.buildError(HTTP_BAD_REQUEST, "Bad Request");
        enable_write(fd);
      } else if (clients[fd].request.host() == HTTP_BAD_REQUEST) {
        clients[fd].response.buildError(HTTP_BAD_REQUEST, "Bad Request");
        enable_write(fd);
      } else {
        // Resolver Location para verificar allow_methods
        int srv_fd = clients[fd].server_fd;
        Location* loc = NULL;
        if (servers.find(srv_fd) != servers.end()) {
          std::string urlPath = clients[fd].request.path;
          size_t qp = urlPath.find('?');
          if (qp != std::string::npos)
            urlPath = urlPath.substr(0, qp);
          loc = servers[srv_fd].mathLocation(urlPath);
        }
        // Verificar allow_methods - rejeitar metodo nao permitido com 405
        if (loc && !loc->isMethodAllowed(clients[fd].request.getMethodString())) {
          clients[fd].response.buildError405(loc->getAllowedMethods());
          if (clients[fd].request.getMethod() == POST) {
            clients[fd].error_pending = true;
          }
          enable_write(fd);
          return;
        }
        // Verificar redirect na location
        if (loc && loc->hasRedirect()) {
          int code = loc->getRedirect().first;
          std::string url = loc->getRedirect().second;
          clients[fd].response.buildRedirect(code, url);
          enable_write(fd);
          return;
        }
        // Verificar client_max_body_size antes de ler o body
        if (clients[fd].request.getMethod() == POST
            && clients[fd].request.getTypeRequest() == LENGTH) {
          size_t contentLength = clients[fd].request.getLength();
          size_t maxBodySize = getMaxBodySize(fd);
          if (maxBodySize > 0 && contentLength > maxBodySize) {
            cleanupCGI(fd);
            clients[fd].response.buildError(HTTP_PAYLOAD_TOO_LARGE, "Payload Too Large");
            clients[fd].error_pending = true;
            enable_write(fd);
            return;
          }
        }
        // Tratar Expect: 100-continue - enviar 100 Continue para o cliente enviar o body
        if (clients[fd].request.getMethod() == POST
            && clients[fd].request.headers.count("expect")
            && clients[fd].request.headers["expect"].find("100-continue") != std::string::npos) {
          const char cont[] = "HTTP/1.1 100 Continue\r\n\r\n";
          send(fd, cont, sizeof(cont) - 1, MSG_NOSIGNAL);
          clients[fd].request.headers.erase("expect");
        }
        // Detect CGI via location cgi_pass config
        bool isCGI = false;
        if (loc) {
          std::string reqPath = clients[fd].request.path;
          size_t qp2 = reqPath.find('?');
          if (qp2 != std::string::npos)
            reqPath = reqPath.substr(0, qp2);
          size_t dotPos = reqPath.find_last_of('.');
          if (dotPos != std::string::npos) {
            std::string ext = reqPath.substr(dotPos);
            if (loc->hasCgi(ext)) {
              isCGI = true;
              clients[fd].cgi_interpreter = loc->getCgiPass().find(ext)->second;
            }
          }
        }
        if (isCGI) {
          int m = clients[fd].request.getMethod();
          if ((m == POST || m == DELETE)
              && clients[fd].request.getTypeRequest() != 0) {
            // CGI POST/DELETE with body: read body first before executing CGI
            if (clients[fd].request.getTypeRequest() == LENGTH)
              clients[fd].request.RequestBodyP(fd);
            else if (clients[fd].request.getTypeRequest() == CHUNKED)
              clients[fd].request.RequestBodyC(fd);
            if (clients[fd].request.isComplet() == LENGTH
                || clients[fd].request.isComplet() == CHUNKED) {
              // Verificar body size para chunked (apos body completo)
              size_t maxBody = getMaxBodySize(fd);
              std::string bodyData = clients[fd].request.getBody();
              if (maxBody > 0 && bodyData.size() > maxBody) {
                cleanupCGI(fd);
                clients[fd].response.buildError(HTTP_PAYLOAD_TOO_LARGE, "Payload Too Large");
                clients[fd].error_pending = true;
                enable_write(fd);
                return;
              }
              handleCGI(fd);
            }
            // else: body not complete yet, wait for next recv
          } else {
            handleCGI(fd);
          }
        } else if (clients[fd].request.isComplet() == HTTP_OK
            && clients[fd].request.getMethod() == DELETE){
          // DELETE without CGI → 405 (server does not delete files directly)
          std::vector<std::string> allow;
          allow.push_back("GET");
          clients[fd].response.buildError405(allow);
          enable_write(fd);
        } else if (clients[fd].request.isComplet() == HTTP_OK
            && clients[fd].request.getMethod() != POST){
          // Resolver Location baseado no path do request
          int srv_fd = clients[fd].server_fd;
          if (servers.find(srv_fd) != servers.end()) {
            std::string urlPath = clients[fd].request.path;
            size_t qp = urlPath.find('?');
            if (qp != std::string::npos)
              urlPath = urlPath.substr(0, qp);
            Location* loc = servers[srv_fd].mathLocation(urlPath);
            if (loc) {
              clients[fd].response.setLocationPath(loc->getPath());
              clients[fd].response.setAutoindex(loc->getAutoindex());
              if (!loc->getRoot().empty())
                clients[fd].response.setRoot(loc->getRoot());
              else
                clients[fd].response.setRoot(servers[srv_fd].getRoot());
              if (!loc->getIndex().empty())
                clients[fd].response.setIndex(loc->getIndex());
            } else {
              clients[fd].response.setAutoindex(false);
              clients[fd].response.setRoot(servers[srv_fd].getRoot());
            }
          }
          clients[fd].response.buildResponse(HTTP_OK, "OK");
          enable_write(fd);
        } else {
          if (clients[fd].request.getTypeRequest() == LENGTH)
            clients[fd].request.RequestBodyP(fd);
          else if (clients[fd].request.getTypeRequest() == CHUNKED)
            clients[fd].request.RequestBodyC(fd);
          if (clients[fd].request.isComplet() == LENGTH
              || clients[fd].request.isComplet() == CHUNKED){
            // Verificar body size apos body completo
            size_t maxBody = getMaxBodySize(fd);
            std::string bodyData = clients[fd].request.getBody();
            if (maxBody > 0 && bodyData.size() > maxBody) {
              cleanupCGI(fd);
              clients[fd].response.buildError(HTTP_PAYLOAD_TOO_LARGE, "Payload Too Large");
              clients[fd].error_pending = true;
              enable_write(fd);
            } else {
              //Adcionar A logica da contrucao da Resposta
              clients[fd].response.buildResponse(HTTP_OK, "OK");
              enable_write(fd);
            }
          }
        }
      }
    }
    if (clients[fd].request.isComplet() == HTTP_BAD_REQUEST) {
      clients[fd].response.buildError(HTTP_BAD_REQUEST, "Bad Request");
      enable_write(fd);
    }    if (clients[fd].request.isComplet() == HTTP_NOT_IMPLEMENTED) {
      clients[fd].response.buildError(HTTP_NOT_IMPLEMENTED, "Not Implemented");
      enable_write(fd);
    }
    if (clients[fd].request.isComplet() == HTTP_VERSION_NOT_SUPPORTED) {
      clients[fd].response.buildError(HTTP_VERSION_NOT_SUPPORTED, "HTTP Version Not Supported");
      enable_write(fd);
    }    // Handle client disconnect (recv returned 0)
    if (clients[fd].request.isComplet() == -42) {
      disconnect(fd);
      return;
    }

  } catch(std::exception& e){
    clients[fd].response.buildError(HTTP_INTERNAL_SERVER_ERROR, "Internal Server Error");
    enable_write(fd);
  }
}

void WebServer::handleCGI(int fd) {
    try {
        std::string cleanPath = clients[fd].request.path;
        size_t qpos = cleanPath.find('?');
        if (qpos != std::string::npos)
            cleanPath = cleanPath.substr(0, qpos);
        
        std::string scriptPath;
        int srv_fd = clients[fd].server_fd;
        if (servers.find(srv_fd) != servers.end()) {
            Location* loc = servers[srv_fd].mathLocation(cleanPath);
            if (loc && !loc->getRoot().empty()) {
                std::string root = loc->getRoot();
                if (!root.empty() && root[root.size() - 1] == '/')
                    root = root.substr(0, root.size() - 1);
                std::string relativePath = cleanPath;
                if (loc->getPath() != "/" && cleanPath.find(loc->getPath()) == 0)
                    relativePath = cleanPath.substr(loc->getPath().size());
                if (relativePath.empty())
                    relativePath = "/";
                scriptPath = root + relativePath;
            } else {
                scriptPath = "." + cleanPath;
            }
        } else {
            scriptPath = "." + cleanPath;
        }
        std::string interpreter = clients[fd].cgi_interpreter;
        std::string queryString = clients[fd].request.getQueryString();
        
        if (interpreter.empty()) {
            clients[fd].response.buildError(500, "Internal Server Error");
            enable_write(fd);
            return;
        }

        // Verify script file exists before trying to execute
        {
            struct stat st;
            if (stat(scriptPath.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
                clients[fd].response.buildError(HTTP_NOT_FOUND, "Not Found");
                enable_write(fd);
                return;
            }
        }
        
        // Build CGI environment
        CGIHandler cgi(scriptPath, interpreter);
        
        Request req;
        req.method = clients[fd].request.getMethodString();
        req.uri = cleanPath;
        req.queryString = queryString;
        req.body = clients[fd].request.getBody();
        req.bodyFilePath = clients[fd].request.getBodyFilePath();
        req.headers = clients[fd].request.headers;
        
        std::vector<std::string> env = cgi.buildEnvironment(req);
        
        // Create executor, fork+exec the CGI
        CGIExecutor executor(scriptPath, interpreter, env);
        executor.execute(req.bodyFilePath);
        
        // Write body via pipe if no temp file
        if (req.bodyFilePath.empty()) {
            if (!req.body.empty())
                executor.writeBody(req.body);
            else
                executor.writeBody("");
        }
        
        // Take ownership of the output pipe
        int cgi_pipe = executor.releasePipeOut();
        pid_t cgi_pid = executor.getPid();
        
        if (cgi_pipe < 0) {
            clients[fd].response.buildError(500, "CGI pipe error");
            enable_write(fd);
            return;
        }
        
        // Set pipe to non-blocking
        int flags = fcntl(cgi_pipe, F_GETFL, 0);
        fcntl(cgi_pipe, F_SETFL, flags | O_NONBLOCK);
        
        // Store CGI state in the client
        clients[fd].cgi_pipe_fd = cgi_pipe;
        clients[fd].cgi_pid = cgi_pid;
        clients[fd].cgi_output.clear();
        clients[fd].cgi_running = true;
        clients[fd].cgi_start_time = time(NULL);
        
        // Map pipe fd -> client fd
        cgi_to_client[cgi_pipe] = fd;
        
        // Add CGI pipe to epoll for reading
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.fd = cgi_pipe;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, cgi_pipe, &ev) < 0) {
            std::cerr << "epoll_ctl ADD cgi pipe failed" << std::endl;
            close(cgi_pipe);
            clients[fd].cgi_running = false;
            clients[fd].cgi_pipe_fd = -1;
            cgi_to_client.erase(cgi_pipe);
            clients[fd].response.buildError(500, "CGI epoll error");
            enable_write(fd);
            return;
        }
        
        // Return immediately - epoll will notify when output is ready
        
    } catch (std::exception& e) {
        std::cerr << "CGI Error: " << e.what() << std::endl;
        clients[fd].response.buildError(500, "CGI Error");
        enable_write(fd);
    }
}

bool WebServer::isCGIPipeFd(int fd) {
    return cgi_to_client.find(fd) != cgi_to_client.end();
}

void WebServer::handleCGIRead(int pipe_fd) {
    // Find which client this pipe belongs to
    std::map<int, int>::iterator it = cgi_to_client.find(pipe_fd);
    if (it == cgi_to_client.end())
        return;
    
    int client_fd = it->second;
    
    // Check client still exists
    if (clients.find(client_fd) == clients.end()) {
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, pipe_fd, NULL);
        close(pipe_fd);
        cgi_to_client.erase(pipe_fd);
        return;
    }
    
    char buf[4096];
    ssize_t n = read(pipe_fd, buf, sizeof(buf));
    
    if (n > 0) {
        // Accumulate CGI output
        clients[client_fd].cgi_output.append(buf, n);
    }
    else if (n == 0 || n < 0) {
        // EOF or error - CGI finished writing
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, pipe_fd, NULL);
        close(pipe_fd);
        cgi_to_client.erase(pipe_fd);
        clients[client_fd].cgi_pipe_fd = -1;
        
        finishCGI(client_fd);
    }
}

void WebServer::finishCGI(int client_fd) {
    if (clients.find(client_fd) == clients.end())
        return;
    
    // Reap the child process and check exit status
    int cgi_exit_code = 0;
    if (clients[client_fd].cgi_pid > 0) {
        int status;
        if (waitpid(clients[client_fd].cgi_pid, &status, 0) > 0) {
            if (WIFEXITED(status))
                cgi_exit_code = WEXITSTATUS(status);
            else if (WIFSIGNALED(status))
                cgi_exit_code = 128 + WTERMSIG(status);
            else
                cgi_exit_code = -1;
        }
        clients[client_fd].cgi_pid = -1;
    }
    
    clients[client_fd].cgi_running = false;

    // If the CGI process exited with an error, return 500
    if (cgi_exit_code != 0) {
        clients[client_fd].response.buildError(500, "Internal Server Error");
        enable_write(client_fd);
        clients[client_fd].cgi_output.clear();
        return;
    }

    // If the CGI produced no output, return 500
    if (clients[client_fd].cgi_output.empty()) {
        clients[client_fd].response.buildError(500, "Internal Server Error");
        enable_write(client_fd);
        return;
    }

    // Parse CGI output using CGIHandler
    std::string cleanPath = clients[client_fd].request.path;
    size_t qpos = cleanPath.find('?');
    if (qpos != std::string::npos)
        cleanPath = cleanPath.substr(0, qpos);
    std::string scriptPath;
    int srv_fd = clients[client_fd].server_fd;
    if (servers.find(srv_fd) != servers.end()) {
        Location* loc = servers[srv_fd].mathLocation(cleanPath);
        if (loc && !loc->getRoot().empty()) {
            std::string root = loc->getRoot();
            if (!root.empty() && root[root.size() - 1] == '/')
                root = root.substr(0, root.size() - 1);
            std::string relativePath = cleanPath;
            if (loc->getPath() != "/" && cleanPath.find(loc->getPath()) == 0)
                relativePath = cleanPath.substr(loc->getPath().size());
            if (relativePath.empty())
                relativePath = "/";
            scriptPath = root + relativePath;
        } else {
            scriptPath = "." + cleanPath;
        }
    } else {
        scriptPath = "." + cleanPath;
    }
    std::string interpreter = clients[client_fd].cgi_interpreter;
    
    CGIHandler cgi(scriptPath, interpreter);
    Response resp = cgi.parseCGIOutput(clients[client_fd].cgi_output);
    
    // Build HTTP response string
    std::string httpResponse = "HTTP/1.1 " + intToString(resp.statusCode) + " " + resp.statusMessage + "\r\n";
    
    for (std::map<std::string, std::string>::iterator it = resp.headers.begin();
         it != resp.headers.end(); ++it) {
        httpResponse += it->first + ": " + it->second + "\r\n";
    }
    
    if (resp.headers.find("Content-Length") == resp.headers.end()) {
        httpResponse += "Content-Length: " + intToString(resp.body.length()) + "\r\n";
    }
    
    httpResponse += "\r\n" + resp.body;
    
    // Store response in WebResponse object — will be sent by EPOLLOUT in SocketEpoll
    clients[client_fd].response.buildCGIResponse(httpResponse, resp.statusCode);
    enable_write(client_fd);
    
    // Clear CGI output buffer
    clients[client_fd].cgi_output.clear();
}

size_t WebServer::getMaxBodySize(int fd) {
    int srv_fd = clients[fd].server_fd;
    if (servers.find(srv_fd) == servers.end())
        return 0;
    std::string urlPath = clients[fd].request.path;
    size_t qp = urlPath.find('?');
    if (qp != std::string::npos)
        urlPath = urlPath.substr(0, qp);
    Location* loc = servers[srv_fd].mathLocation(urlPath);
    if (loc && loc->getClientMaxBodySize() > 0)
        return loc->getClientMaxBodySize();
    return servers[srv_fd].getClientMaxBodySize();
}

void WebServer::checkTimeouts() {
    time_t now = time(NULL);
    std::vector<int> to_disconnect;

    for (std::map<int, ConnectClient>::iterator it = clients.begin();
         it != clients.end(); ++it) {
        int srv_fd = it->second.server_fd;
        size_t timeout = 60; // fallback default
        if (servers.find(srv_fd) != servers.end())
            timeout = servers[srv_fd].getKeepaliveTimeout();
        if (timeout == 0)
            continue;

        if (it->second.cgi_running) {
            // Use keepalive_timeout as the CGI execution timeout
            double elapsed = difftime(now, it->second.cgi_start_time);
            if (elapsed >= static_cast<double>(timeout)) {
                int client_fd = it->first;
                // Kill the CGI process
                if (it->second.cgi_pid > 0) {
                    kill(it->second.cgi_pid, SIGKILL);
                    int status;
                    waitpid(it->second.cgi_pid, &status, WNOHANG);
                    clients[client_fd].cgi_pid = -1;
                }
                // Remove CGI pipe from epoll and close it
                if (it->second.cgi_pipe_fd >= 0) {
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, it->second.cgi_pipe_fd, NULL);
                    cgi_to_client.erase(it->second.cgi_pipe_fd);
                    close(it->second.cgi_pipe_fd);
                    clients[client_fd].cgi_pipe_fd = -1;
                }
                clients[client_fd].cgi_running = false;
                clients[client_fd].response.buildError(HTTP_GATEWAY_TIMEOUT, "Gateway Timeout");
                clients[client_fd].response.sendResponse(client_fd);
                logAccess(client_fd, 504, clients[client_fd].response.getResponseSize());
                to_disconnect.push_back(client_fd);
            }
            continue;
        }

        double idle = difftime(now, it->second.last_activity);
        if (idle >= static_cast<double>(timeout)) {
            // Send 408 Request Timeout before disconnecting
            clients[it->first].response.buildError(HTTP_REQUEST_TIMEOUT, "Request Timeout");
            clients[it->first].response.sendResponse(it->first);
            //logAccess(it->first, 408, clients[it->first].response.getResponseSize());
            to_disconnect.push_back(it->first);
        }
    }

    for (size_t i = 0; i < to_disconnect.size(); ++i)
        disconnect(to_disconnect[i]);
}

void WebServer::logAccess(int fd, int statusCode, size_t responseSize) {
    std::string ip = "0.0.0.0";
    std::string method = "???";
    std::string path = "/";

    if (clients.find(fd) != clients.end()) {
        ip = clients[fd].client_ip;
        method = clients[fd].request.getMethodString();
        path = clients[fd].request.path;
    }

    // Format timestamp: [DD/Mon/YYYY HH:MM:SS]
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char timebuf[64];
    strftime(timebuf, sizeof(timebuf), "%d/%b/%Y %H:%M:%S", t);

    // Format: 127.0.0.1 - - [17/Dec/2025 15:30:45] "GET /path HTTP/1.1" 200 1234
    std::string sizeStr = (responseSize > 0) ? intToString(static_cast<int>(responseSize)) : "-";

    // Color for status code: green=2xx, yellow=3xx, red=4xx/5xx
    std::string statusColor;
    if (statusCode >= 200 && statusCode < 300)
        statusColor = "\033[1;32m"; // bold green
    else if (statusCode >= 300 && statusCode < 400)
        statusColor = "\033[1;33m"; // bold yellow
    else
        statusColor = "\033[1;31m"; // bold red

    std::cout << "\033[36m" << ip << "\033[0m"
              << " - - "
              << "\033[2m[" << timebuf << "]\033[0m"
              << " \"\033[1m" << method << " " << path << " HTTP/1.1\033[0m\" "
              << statusColor << statusCode << "\033[0m "
              << sizeStr << std::endl;
}

WebServer::WebServer(){
}

WebServer::WebServer(std::vector<ServerConfig> server){
	this->init(server);
}


std::map<int, ServerConfig>::iterator WebServer::getSend(){
	return (servers.end());
}

std::map<int, ServerConfig>::iterator WebServer::getSbegin(){
	return (servers.begin());
}

std::map<int, ConnectClient> WebServer::rClients(){
  return (clients);
}


WebServer::~WebServer(){}
