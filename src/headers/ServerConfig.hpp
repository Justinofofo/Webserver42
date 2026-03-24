/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: justino-samuel <justino-samuel@student.    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 09:27:19 by jsamuel           #+#    #+#             */
/*   Updated: 2026/02/22 01:32:35 by justino-sam      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include "Location.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <map>

class ServerConfig{

    private:
        std::vector<int>            _ports;
        std::vector<std::string>    _serverNames;
        std::string                 _root;
        std::vector<std::string>    _index;
        size_t _clientMaxBodySize;
        size_t _keepaliveTimeout;
        std::map<int, std::string>  _errorPages;
        std::vector <Location>      _locations;
        int fd;
        int status;

    public:
        //==================Constructors===================
        ServerConfig();
        ServerConfig(const ServerConfig& other);
        ServerConfig& operator=(const ServerConfig& other);
        ~ServerConfig();

        //==================Setters========================
        void    addPort(int port);
        void    addServerName(const std::string& name);
        void    setRoot(const std::string& root);
        void    setIndex(const std::vector<std::string>& index);
        void    setClientMaxBodySize(size_t size);
        void    setKeepaliveTimeout(size_t seconds);
        void    addErrorPage(int code, const std::string& page);
        void    addLocation(const Location& location);
        void    setFd(int fd) { this->fd = fd; }
        void    setStatus(bool status) { this->status = status; }

        //===================Getters=====================
        const std::vector<int>&           getPorts() const;
        const std::vector<std::string>&   getServerNames() const;
        const std::string&                getRoot() const;
        const std::vector<std::string>&   getIndex() const;
        size_t                            getClientMaxBodySize() const;
        size_t                            getKeepaliveTimeout() const;
        const std::map<int, std::string>& getErrorPages() const;
        const std::vector<Location>&      getLocation() const;
        int                               getFd() const;
        std::string                       getErrorPage(int code) const;
        int                               getStatus() const;


        //====================Consult_Methods===================
        bool    hasPort(int port) const;
        bool    matchesHost(const std::string& host) const;

        /*
         * Encontra a Location mais específica que corresponde ao URI.
         * Ex: URI "/upload/img.png" -> Location "/upload"
         * Retorna NULL se nenhuma coincidir.
         */
        Location*   mathLocation(const std::string& uri);

};


#endif
