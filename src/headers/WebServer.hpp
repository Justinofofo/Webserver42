/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebServer.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 16:09:14 by taguinal          #+#    #+#             */
/*   Updated: 2025/12/16 19:30:55 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP


# include <sys/socket.h>
# include <netinet/in.h>
# include <arpa/inet.h>
# include <iostream>
# include <vector>
# include <map>
# include <cstring>
# include <unistd.h>
# include <errno.h>
# include <sstream>
# include "ConnectClient.hpp"
# include <sys/epoll.h>
# include "HttpStatus.hpp"
# include <string>
#include <sstream>
#include <fstream>
#include "Config.hpp"
#include <sys/wait.h>




#define BACKLOG 1024
/*
struct Location{
	std::string root;
	std::vector<std::string> index;
};*/

struct Server{
	int	server_fd;
	int listen; //Porta do Servidor
	std::string name; //Nome do Servidor
	bool auto_index; //Premissão para Listagem de Arquivos
	std::string root; //Directorio onde consta os ficheiro
	std::vector<std::string> index; //Possiveis Ficheiros
	std::vector<Location> location;
	bool status; //Este status servira para verificar caso um servidor nao for inicializado
  int epoll_fd;
};

class WebServer{
	private:
		std::map<int, ServerConfig> servers;
		std::map<int, int> cgi_to_client; // cgi_pipe_fd -> client_fd
    int epoll_fd;
		void	init(std::vector<ServerConfig> server);
	public:
		WebServer();
		WebServer(std::vector<ServerConfig> server);
		WebServer(const WebServer& copy);
		WebServer& operator=(const WebServer& other);
		std::map<int, ConnectClient> clients;
		bool	isServerFd(int fd);
		void	addServer(const ServerConfig& server);
		void	addClient(int fd, int server_fd);
		void	disconnect(int fd);
		void	sendR();
		void	receive(int fd);
    void handleCGI(int fd);
    bool isCGIPipeFd(int fd);
    void handleCGIRead(int pipe_fd);
    void finishCGI(int client_fd);
    void  setEpool(int epoll_fd);
    std::map<int, ConnectClient> rClients(); //Teste

	std::map<int, ServerConfig>::iterator getSbegin();
	std::map<int, ServerConfig>::iterator getSend();

    void  enable_write(int fd);
    void  disable_write(int fd);
    void  checkTimeouts();
    size_t getMaxBodySize(int fd);
    void  cleanupCGI(int fd);
    void  logAccess(int fd, int statusCode, size_t responseSize);
    bool  getCon();
		~WebServer();
};


void	error();
std::vector<std::string> split(const std::string text, char del);
std::string intToString(int value);

#endif
