/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConnectClient.hpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/28 00:56:31 by taguinal          #+#    #+#             */
/*   Updated: 2025/11/28 08:07:11 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECT_CLIENT_HPP
# define CONNECT_CLIENT_HPP

# include "WebRequest.hpp"
# include "WebResponse.hpp"
# include <ctime>

struct	ConnectClient{
	WebRequest request;
	WebResponse response;
	bool	peding_write;
	int	server_fd;
	std::string client_ip;
	// CGI async state
	int	cgi_pipe_fd;
	pid_t	cgi_pid;
	std::string	cgi_output;
	bool	cgi_running;
	time_t	cgi_start_time;
	std::string	cgi_interpreter;
	// Keep-alive timeout
	time_t	last_activity;
	// Error response pending (413 etc) - drain socket, don't process
	bool	error_pending;
	// 100 Continue pending - send via EPOLLOUT
	bool	needs_100_continue;

	ConnectClient() : peding_write(false), server_fd(-1),
		cgi_pipe_fd(-1), cgi_pid(-1), cgi_running(false), cgi_start_time(0),
		last_activity(time(NULL)), error_pending(false), needs_100_continue(false) {}
};


#endif
