/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Location.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: justino-samuel <justino-samuel@student.    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 09:27:01 by jsamuel           #+#    #+#             */
/*   Updated: 2026/02/22 01:55:22 by justino-sam      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <string>
#include <vector>
#include <map>
#include <utility>

class Location {

    private:
        std::string                                 _path;
        std::string                                 _root;
        std::string                                 _index;
        std::string                                 _uploadStore;
        std::vector<std::string>                    _allowedMethods;
        std::map<std::string, std::string>          _cgiPass;
        std::pair<int, std::string>                 _redirect;
        size_t                                      _clientMaxBodySize;
        bool                                        _autoindex;
        bool                                        _hasRedirect;

    public:
        //========================CONSTRUTORES======================
        Location();
        Location(const Location&);
        Location& operator=(const Location&);
        ~Location();

        //==========================Setters=========================
        void    setPath(const std::string& path);
        void    setRoot(const std::string& root);
        void    setIndex(const std::string& index);
        void    setUploadStore(const std::string& store);
        void    setAllowedMethods(const std::vector<std::string>& methods);
        void    addCgiPass(const std::string& ext, const std::string& binary);
        void    setRedirect(int code, const std::string& url);
        void    setClientMaxBodySize(size_t size);
        void    setAutoindex(bool value);

        //========================Getters===========================
        const std::string&                          getPath() const;
        const std::string&                          getRoot() const;
        const std::string&                          getIndex() const;
        const std::string&                          getUploadStore() const;
        const std::vector<std::string>&             getAllowedMethods() const;
        const std::map<std::string, std::string>&   getCgiPass() const;
        const std::pair<int, std::string>&          getRedirect() const;
        size_t                                      getClientMaxBodySize() const;
        bool                                        getAutoindex() const;
        bool                                        hasRedirect() const;
        
        //====================Consult_Methods========================
        bool    isMethodAllowed(const std::string& method) const;
        bool hasCgi(const std::string& ext) const;
        bool isUploadEnabled() const;
};

#endif
