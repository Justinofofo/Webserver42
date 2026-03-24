/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: justino-samuel <justino-samuel@student.    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 09:26:15 by jsamuel           #+#    #+#             */
/*   Updated: 2026/02/23 12:45:18 by justino-sam      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIG_HPP
#define CONFIG_HPP

#include "ServerConfig.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <stdexcept>

class Config{

    private:
        std::vector<ServerConfig> _servers;
        std::string _filepath;

        //=================Intern_Methods_Parsing============
        ServerConfig    _parseServerBlock(std::ifstream& file);
        Location        _parseLocationBlock(std::ifstream& file, const std::string& firstLine);

        void            _parseListenDirective(const std::string& line, ServerConfig& server);
        void            _parseServerNameDirective(const std::string& line, ServerConfig& server);
        void            _parseRootDirective(const std::string& line, ServerConfig& server);
        void            _parseIndexDirective(const std::string& line, ServerConfig& server);
        void            _parseMaxBodySizeDirective(const std::string&, ServerConfig& server);
        void            _parseKeepaliveTimeoutDirective(const std::string& line, ServerConfig& server);
        void            _parseErrorPageDirective(const std::string&, ServerConfig& server);
        
        void            _parseAllowMethodsDirective(const std::string& line, Location& loc);
        void            _parseAutoIndexDirective(const std::string& line, Location& loc);
        void            _parseReturnDirective(const std::string& line, Location& loc);
        void            _parseCgiPassDirective(const std::string& line, Location& loc);
        void            _parseUpLoadStoreDirective(const std::string& line, Location& loc);

        //=================Auxilhary_Function=================
        std::string                 _trim(const std::string& str) const;
        std::string                 _parseValue(const std::string& line) const;
        std::vector<std::string>    _parseValues(const std::string& line) const;
        size_t                      _parseSize(const std::string& line) const;
        std::string                 _extractLocationPath(const std::string& line) const;
        bool                        _parseBoolean(const std::string& line) const;

        void                        _validate() const;

    public:
        //===================CONSTRUCTORS======================
        Config();
        Config(const std::string& filepath);
        Config(const Config& other);
        Config& operator=(const Config& other);
        ~Config();


        //==================Public_Interface====================
        void                                parse(const std::string& filepath);
        const std::vector<ServerConfig>&    getServers() const;
        ServerConfig*                       getServerByPort(int port);
        ServerConfig*                       getServerByHost(const std::string& host, int port);
        void infoCofing() const;

        //====================Self_Exception=====================
        class   ParseException : public std::runtime_error
        {
            public:
                explicit ParseException(const std::string& msg)
                    : std::runtime_error("config error: " +msg) {}
        };

};

#endif