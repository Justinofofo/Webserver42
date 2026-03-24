/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/11 02:11:01 by taguinal          #+#    #+#             */
/*   Updated: 2026/03/12 17:30:56 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/WebServer.hpp"

std::vector<std::string> split(const std::string text, char del){
	std::vector<std::string> requestLine;
	std::stringstream ss(text);
	std::string tmp;
	while (std::getline(ss, tmp, del))
		requestLine.push_back(tmp);
	return (requestLine);
}

std::string intToString(int value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}
