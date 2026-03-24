/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/08 17:43:12 by taguinal          #+#    #+#             */
/*   Updated: 2026/03/12 17:30:53 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/WebServer.hpp"

void	error(){
	int	err = errno;
	char	*errorMessage = std::strerror(err);
	std::cerr << errorMessage << std::endl;
}
