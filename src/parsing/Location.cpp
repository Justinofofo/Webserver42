/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Location.cpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:30:45 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:30:46 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/Location.hpp"
#include <algorithm>

//==============CONSTRUTORS================

Location::Location()
    : _path("/"),
      _root(""),
      _index("index.html"),
      _uploadStore(""),
      _redirect(std::make_pair(0, "")),
      _clientMaxBodySize(0), 
      _autoindex(false),
      _hasRedirect(false)
{ 
       _allowedMethods.push_back("GET"); 
}

Location::Location(const Location& other)
    : _path(other._path),
      _root(other._root),
      _index(other._index),
      _uploadStore(other._uploadStore),
      _allowedMethods(other._allowedMethods),
      _cgiPass(other._cgiPass),
      _redirect(other._redirect),
      _clientMaxBodySize(other._clientMaxBodySize),
      _autoindex(other._autoindex),
      _hasRedirect(other._hasRedirect)
{}

Location& Location::operator=(const Location& other)
{
    if (this != &other)
    {
        _path               = other._path;
        _root               = other._root;
        _index              = other._index;
        _uploadStore        = other._uploadStore;
        _allowedMethods     = other._allowedMethods;
        _cgiPass            = other._cgiPass;
        _redirect           = other._redirect;
        _clientMaxBodySize  = other._clientMaxBodySize;
        _autoindex          = other._autoindex;
        _hasRedirect        = other._hasRedirect;
    }
    return *this;
}

Location::~Location() {}

//====================Setters======================

void    Location::setPath(const std::string& path)             { _path = path; }
void    Location::setRoot(const std::string& root)             { _root = root; }
void    Location::setIndex(const std::string& index)           { _index = index; }
void    Location::setUploadStore(const std::string& store)     { _uploadStore = store; }
void    Location::setClientMaxBodySize(size_t size)            { _clientMaxBodySize = size; }
void    Location::setAutoindex(bool value)                     { _autoindex = value; }

void    Location::setAllowedMethods(const std::vector<std::string>& methods)
{
    _allowedMethods = methods;
}

void    Location::addCgiPass(const std::string& ext, const std::string& binary)
{
    _cgiPass[ext] = binary;
}

void    Location::setRedirect(int code, const std::string& url)
{
    _redirect = std::make_pair(code, url);
    _hasRedirect = true;
}

//===================Getters========================

const std::string&                          Location::getPath() const               { return _path; }
const std::string&                          Location::getRoot() const               { return _root; }
const std::string&                          Location::getIndex() const              { return _index; }
const std::string&                          Location::getUploadStore() const        { return _uploadStore; }
const std::vector<std::string>&             Location::getAllowedMethods() const     { return _allowedMethods; }
const std::map<std::string, std::string>&   Location::getCgiPass() const           { return _cgiPass; }
const std::pair<int, std::string>&          Location::getRedirect() const          { return _redirect; }
size_t                                      Location::getClientMaxBodySize() const  { return _clientMaxBodySize; }
bool                                        Location::getAutoindex() const          { return _autoindex; }
bool                                        Location::hasRedirect() const           { return _hasRedirect; }

//====================Consult_Methods========================

bool    Location::isMethodAllowed(const std::string& method) const
{
    return std::find(_allowedMethods.begin(), _allowedMethods.end(), method)
            != _allowedMethods.end();
}

bool Location::hasCgi(const std::string& ext) const
{
    return _cgiPass.find(ext) != _cgiPass.end();
}

bool Location::isUploadEnabled() const
{
    return !_uploadStore.empty();
}