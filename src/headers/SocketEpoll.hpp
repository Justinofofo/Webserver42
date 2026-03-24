/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketEpoll.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 21:24:47 by taguinal          #+#    #+#             */
/*   Updated: 2025/11/26 06:46:52 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SOCKETEPOLL_HPP
# define SOCKETEPOLL_HPP

# include <iostream>         // std::cout, std::cerr
# include <sys/epoll.h>      // epoll_create1(), epoll_ctl(), epoll_wait()
# include <unistd.h>         // close()
# include <fcntl.h>          // fcntl(), O_NONBLOCK
# include "WebServer.hpp"    // acesso ao servidor, portas, fd
# include <map>
# include "../cgi/CGIHandler.hpp"

# define MAX_EVENTS 10

class	SocketEpoll{
	private:
		int	epoll_fd;
		int	nfds;
		int	conn_sock;
		struct epoll_event ev;
		struct epoll_event events[MAX_EVENTS];
		void initEpoll(WebServer& web_server);
	public:
		SocketEpoll(WebServer& web_server);
		SocketEpoll(const SocketEpoll& copy);
		SocketEpoll operator=(const SocketEpoll& other);
		~SocketEpoll();

		void	run(WebServer& web_server);
};

#endif
