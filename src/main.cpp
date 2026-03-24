/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/20 19:36:21 by taguinal          #+#    #+#             */
/*   Updated: 2025/11/27 00:16:46 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "./headers/WebServer.hpp"
#include "./headers/SocketEpoll.hpp"
#include <signal.h>

int main(int ac, char *av[])
{
	signal(SIGPIPE, SIG_IGN);
	std::string path;
	if (ac == 2)
	{
		path = av[1];

		try
		{
			Config conf(path);
			//conf.infoCofing();
			WebServer web(conf.getServers());
			SocketEpoll ep(web);
			ep.run(web);

			return 0;
		}
		catch (const std::exception &e)
		{
			return 1;
		}
	}
	else
		std::cout << "./webserv config/default.conf" << std::endl;
	return (1);
}
