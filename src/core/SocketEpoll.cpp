/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketEpoll.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 21:24:47 by taguinal          #+#    #+#             */
/*   Updated: 2025/12/08 21:10:49 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/SocketEpoll.hpp"
#include <signal.h>

static volatile sig_atomic_t g_shutdown = 0;

static void shutdownHandler(int sig) {
  (void)sig;
  g_shutdown = 1;
}

void	SocketEpoll::initEpoll(WebServer& web_server){
	epoll_fd = epoll_create(1024);
	if (epoll_fd == -1){
		error();
		throw std::runtime_error("Error: eppol_create1\n");
	}
	ev.events = EPOLLIN;
	for (std::map<int, ServerConfig>::iterator it = web_server.getSbegin(); it != web_server.getSend(); it++){
		ev.data.fd = it->second.getFd();
		if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, it->second.getFd(), &ev) == -1){
			error();
			throw std::runtime_error("Error: eppol_ctl\n");
		}
	}
  web_server.setEpool(epoll_fd);
}

void	SocketEpoll::run(WebServer& web_server){
  signal(SIGTERM, shutdownHandler);
  signal(SIGINT, shutdownHandler);
  while (!g_shutdown){
    nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);
    if (nfds == -1){
      if (errno == EINTR)
        continue;
      error();
      throw std::runtime_error("Error: epoll_wait\n");
    }
    for (int n = 0; n < nfds; n++){
      if (web_server.isServerFd(events[n].data.fd)){
        conn_sock = accept(events[n].data.fd, NULL, NULL);
        if (conn_sock < 0){
          error();
          continue ;
        }
        fcntl(conn_sock, F_SETFL, O_NONBLOCK);
        ev.events = EPOLLIN | EPOLLET;
        ev.data.fd = conn_sock;
        try {
          if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, conn_sock,
                &ev) == -1) {
            error();
            throw std::runtime_error("Error: conn_sock");
          }
          web_server.addClient(conn_sock, events[n].data.fd);
        }catch(std::exception &e){
          std::cerr << e.what() << std::endl;
        }
      } else if (web_server.isCGIPipeFd(events[n].data.fd)){
        // CGI pipe has data or closed
        web_server.handleCGIRead(events[n].data.fd);
      } else {
        int fd = events[n].data.fd;
        // Handle connection errors and hangups
        if ((events[n].events & (EPOLLHUP | EPOLLERR))
            && !(events[n].events & EPOLLIN)
            && !(events[n].events & EPOLLOUT)) {
          web_server.disconnect(fd);
          continue;
        }
        if (events[n].events & EPOLLIN) {
          web_server.receive(fd);
        }
        // After receive(), the client may have been disconnected (e.g. bad request).
        // Check it still exists before handling EPOLLOUT.
        if ((events[n].events & EPOLLOUT)
            && web_server.clients.find(fd) != web_server.clients.end()) {
          // Handle 100 Continue flag first
          if (web_server.clients[fd].needs_100_continue) {
            const char cont[] = "HTTP/1.1 100 Continue\r\n\r\n";
            send(fd, cont, sizeof(cont) - 1, MSG_NOSIGNAL);
            web_server.clients[fd].needs_100_continue = false;
            web_server.disable_write(fd);
            continue;
          }
          if (!web_server.clients[fd].response.isResponseReady()) {
            continue;
          }
          int statusCode = web_server.clients[fd].response.getStatusCode();
          size_t respSize = web_server.clients[fd].response.getResponseSize();
          web_server.clients[fd].response.sendResponse(fd);
          // If response not fully sent yet, wait for next EPOLLOUT
          if (web_server.clients[fd].response.isResponseReady()) {
            continue;
          }
          web_server.logAccess(fd, statusCode, respSize);
          if (!web_server.clients[fd].response.getCon()) {
            if (web_server.clients[fd].error_pending) {
              // Graceful close: send FIN so browser receives the error page,
              // then keep draining reads until EOF to avoid TCP RST.
              shutdown(fd, SHUT_WR);
              web_server.disable_write(fd);
            } else {
              // Normal Connection: close -> disconnect
              web_server.disconnect(fd);
            }
          } else {
            // Connection: keep-alive -> keep open, reset timeout
            web_server.clients[fd].last_activity = time(NULL);
            web_server.disable_write(fd);
          }
        }
      }
    }
    // Check for idle keep-alive connections
    web_server.checkTimeouts();
  }
  // ── Graceful shutdown ──
  std::cout << "\n\033[1;33mShutting down...\033[0m" << std::endl;
  // Close all client connections and reap CGI children
  std::vector<int> client_fds;
  for (std::map<int, ConnectClient>::iterator it = web_server.clients.begin();
       it != web_server.clients.end(); ++it)
    client_fds.push_back(it->first);
  for (size_t i = 0; i < client_fds.size(); ++i)
    web_server.disconnect(client_fds[i]);
  // Close server listening sockets
  for (std::map<int, ServerConfig>::iterator it = web_server.getSbegin();
       it != web_server.getSend(); ++it) {
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, it->first, NULL);
    close(it->first);
  }
  // Close epoll fd
  close(epoll_fd);
  std::cout << "\033[1;32mServer stopped cleanly.\033[0m" << std::endl;
}


SocketEpoll::SocketEpoll(WebServer& web_server){
	this->initEpoll(web_server);
}

SocketEpoll SocketEpoll::operator=(const SocketEpoll& other){
	return (other);
}

SocketEpoll::SocketEpoll(const SocketEpoll &copy){
	(void)copy;
}
    int  complet;

SocketEpoll::~SocketEpoll(){}
