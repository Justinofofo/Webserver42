/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/23 19:45:29 by jsamuel           #+#    #+#             */
/*   Updated: 2026/03/12 17:30:49 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/ServerConfig.hpp"
#include <algorithm>
//=========================Construtors==========================

ServerConfig::ServerConfig()
    : _root("/var/www/html"),
      _clientMaxBodySize(1048576), // 1MB default
      _keepaliveTimeout(60), // 60s default
      fd(-1),
      status(true)
{
    _index.push_back("index.html");
}

ServerConfig::ServerConfig(const ServerConfig& other)
    : _ports(other._ports),
      _serverNames(other._serverNames),
      _root(other._root),
      _index(other._index),
      _clientMaxBodySize(other._clientMaxBodySize),
      _keepaliveTimeout(other._keepaliveTimeout),
      _errorPages(other._errorPages),
      _locations(other._locations),
      fd(other.fd),
      status(other.status)
{}


int ServerConfig::getStatus() const {
    return status;
}
//void ServerConfig::setFd(int fd) { this->fd = fd; }

int ServerConfig::getFd() const { return fd; }

ServerConfig& ServerConfig::operator=(const ServerConfig& other)
{
    if (this != &other)
    {
        _ports              = other._ports;
        _serverNames        = other._serverNames;
        _root               = other._root;
        _index              = other._index;
        _clientMaxBodySize  = other._clientMaxBodySize;
        _keepaliveTimeout   = other._keepaliveTimeout;
        _errorPages         = other._errorPages;
        _locations          = other._locations;
        fd                  = other.fd;
        status              = other.status;
    }
    return *this;
}

ServerConfig::~ServerConfig() {}

//=========================Setters==================================

void    ServerConfig::addPort(int port) { 
    _ports.push_back(port); 
}
void    ServerConfig::addServerName(const std::string& name) { 
    _serverNames.push_back(name); 
}
void    ServerConfig::setRoot(const std::string& root){ 
    _root = root; 
}
void    ServerConfig::setIndex(const std::vector<std::string>& index){ 
    _index = index; 
}
void    ServerConfig::setClientMaxBodySize(size_t size){ 
    _clientMaxBodySize = size; 
}
void    ServerConfig::setKeepaliveTimeout(size_t seconds){
    _keepaliveTimeout = seconds;
}
void    ServerConfig::addLocation(const Location& location){ 
    _locations.push_back(location); 
}

void    ServerConfig::addErrorPage(int code, const std::string& page)
{
    _errorPages[code] = page;
}

//===================Getters=====================

const std::vector<int>&             ServerConfig::getPorts() const{
    return _ports;
}

const std::vector<std::string>&     ServerConfig::getServerNames() const{
    return _serverNames;
}
const std::string&                  ServerConfig::getRoot() const{
    return _root;
}
const std::vector<std::string>&     ServerConfig::getIndex() const{
    return _index;
}
size_t                              ServerConfig::getClientMaxBodySize() const{
    return _clientMaxBodySize;
}
size_t                              ServerConfig::getKeepaliveTimeout() const{
    return _keepaliveTimeout;
}
const std::map<int, std::string>&   ServerConfig::getErrorPages() const
{
    return _errorPages;
}
const std::vector<Location>&        ServerConfig::getLocation() const {
    return _locations;
}

std::string ServerConfig::getErrorPage(int code) const
{
    std::map<int, std::string>::const_iterator it = _errorPages.find(code);
    if(it != _errorPages.end())
        return it->second;
    return "";
}

//====================Consult_Methods===================

bool    ServerConfig::hasPort(int port) const
{
    return std::find(_ports.begin(), _ports.end(), port) != _ports.end();
}

bool    ServerConfig::matchesHost(const std::string& host) const
{
    return std::find(_serverNames.begin(), _serverNames.end(), host)
            != _serverNames.end();
}

Location*    ServerConfig::mathLocation(const std::string& uri)
{
    Location* bestMatch = NULL;
    size_t    bestLength = 0;

    for(size_t i = 0; i < _locations.size(); i++)
    {
        const std::string& locPath = _locations[i].getPath();

        //verifica se o URI começa com o path da location
        if(uri.find(locPath) == 0)
        {
            //Garante que é um math completo de segmento
            //Ex: location "/up" não deve casar com "/upload"
            if(locPath.length() == uri.length() ||
               uri[locPath.length()] == '/' || 
               locPath[locPath.length() - 1] == '/')
            {
                if(locPath.length() > bestLength)
                {
                    bestMatch   = &_locations[i];
                    bestLength  = locPath.length(); 
                }
            }
        }
    }
    return bestMatch;
}