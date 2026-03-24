/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:30:41 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:30:42 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/Config.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cctype>

//===================CONSTRUCTORS======================

Config::Config() : _filepath("") {}

Config::Config(const Config &other)
    : _servers(other._servers),
      _filepath(other._filepath)
{
}

void Config::infoCofing() const
{
    std::cout << "Config file path: " << _filepath << std::endl;
    for (size_t i = 0; i < _servers.size(); i++)
    {
        std::cout << "Server " << i + 1 << ":" << std::endl;
        std::cout << "  Ports: ";
        const std::vector<int> &ports = _servers[i].getPorts();
        for (size_t j = 0; j < ports.size(); j++)
            std::cout << ports[j] << " ";
        std::cout << std::endl;

        std::cout << "  Server Names: ";
        const std::vector<std::string> &names = _servers[i].getServerNames();
        for (size_t j = 0; j < names.size(); j++)
            std::cout << names[j] << " ";
        std::cout << std::endl;

        std::cout << "  Root: " << _servers[i].getRoot() << std::endl;

        std::cout << "  Index: ";
        const std::vector<std::string> &index = _servers[i].getIndex();
        for (size_t j = 0; j < index.size(); j++)
            std::cout << index[j] << " ";
        std::cout << std::endl;

        std::cout << "  Client Max Body Size: " << _servers[i].getClientMaxBodySize() << std::endl;
        std::cout << "  Keepalive Timeout: " << _servers[i].getKeepaliveTimeout() << "s" << std::endl;
        std::cout << "  Error Pages: ";
        const std::map<int, std::string> &errorPages = _servers[i].getErrorPages();
        for (std::map<int, std::string>::const_iterator it = errorPages.begin(); it != errorPages.end(); ++it)
            std::cout << it->first << "->" << it->second << " ";
        std::cout << std::endl;
        std::cout << "  Locations: " << _servers[i].getLocation().size() << std::endl;
        for (size_t j = 0; j < _servers[i].getLocation().size(); j++)
        {
            const Location &loc = _servers[i].getLocation()[j];
            std::cout << "    Location " << j + 1 << ":" << std::endl;
            std::cout << "      Path: " << loc.getPath() << std::endl;
            std::cout << "      Root: " << loc.getRoot() << std::endl;
            std::cout << "      Index: " << loc.getIndex() << std::endl;
            std::cout << "      Upload Store: " << loc.getUploadStore() << std::endl;
            std::cout << "      Allowed Methods: ";
            const std::vector<std::string> &methods = loc.getAllowedMethods();
            for (size_t k = 0; k < methods.size(); k++)
                std::cout << methods[k] << " ";
            std::cout << std::endl;
            std::cout << "      CGI Pass: ";
            const std::map<std::string, std::string> &cgiPass = loc.getCgiPass();
            for (std::map<std::string, std::string>::const_iterator it = cgiPass.begin(); it != cgiPass.end(); ++it)
                std::cout << it->first << "->" << it->second << " ";
            std::cout << std::endl;
            if (loc.hasRedirect())
                std::cout << "      Redirect: " << loc.getRedirect().first << "->" << loc.getRedirect().second
                          << std::endl;
            else
                std::cout << "      Redirect: None" << std::endl;
            std::cout << "      Client Max Body Size: " << loc.getClientMaxBodySize() << std::endl;
            std::cout << "      Autoindex: " << (loc.getAutoindex() ? "On" : "Off") << std::endl;
        }
        std::cout << std::endl;
    }
}

Config::Config(const std::string &filepath) : _filepath(filepath)
{
    try
    {
        parse(filepath);
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        throw; // Re-throw para que o chamador saiba que houve um erro
    }
}

Config &Config::operator=(const Config &other)
{
    if (this != &other)
    {
        _servers = other._servers;
        _filepath = other._filepath;
    }
    return *this;
}

Config::~Config() {}

//==================Public_Interface====================

void Config::parse(const std::string &filepath)
{
    _filepath = filepath;

    std::ifstream file(filepath.c_str());
    if (!file.is_open())
        throw ParseException("Cannot open file: " + filepath);

    std::string line;
    while (std::getline(file, line))
    {
        line = _trim(line);

        // Ignora comentarios e linhas vazias
        if (line.empty() || line[0] == '#')
            continue;
        if (line == "server {" || line == "server{")
        {
            ServerConfig server = _parseServerBlock(file);
            _servers.push_back(server);
        }
        else if (!line.empty())
            throw ParseException("Unexpected token outside server block: " + line);
    }

    if (_servers.empty())
        throw ParseException("No server block found in config file");

    _validate();
}

const std::vector<ServerConfig> &Config::getServers() const { return _servers; }

ServerConfig *Config::getServerByPort(int port)
{
    for (size_t i = 0; i < _servers.size(); i++)
    {
        if (_servers[i].hasPort(port))
            return &_servers[i];
    }
    return NULL;
}

ServerConfig *Config::getServerByHost(const std::string &host, int port)
{
    // primeiro tenta o match exato por nome
    for (size_t i = 0; i < _servers.size(); i++)
    {
        if (_servers[i].hasPort(port) && _servers[i].matchesHost(host))
            return &_servers[i];
    }
    // FallBack: primeiro servidor na porta
    return getServerByPort(port);
}

//=======================BLOCK_PARSING============================

ServerConfig Config::_parseServerBlock(std::ifstream &file)
{
    ServerConfig server;
    std::string line;

    while (std::getline(file, line))
    {
        line = _trim(line);

        if (line.empty() || line[0] == '#')
            continue;

        if (line == "}")
            return server;

        if (line.find("listen") == 0)
            _parseListenDirective(line, server);
        else if (line.find("server_name") == 0)
            _parseServerNameDirective(line, server);
        else if (line.find("root") == 0)
            _parseRootDirective(line, server);
        else if (line.find("index") == 0)
            _parseIndexDirective(line, server);
        else if (line.find("keepalive_timeout") == 0)
            _parseKeepaliveTimeoutDirective(line, server);
        else if (line.find("client_max_body_size") == 0)
            _parseMaxBodySizeDirective(line, server);
        else if (line.find("error_page") == 0)
            _parseErrorPageDirective(line, server);
        else if (line.find("location") == 0)
        {
            Location loc = _parseLocationBlock(file, line);
            server.addLocation(loc);
        }
        else
            throw ParseException("Unknow directive in server block: " + line);
    }
    throw ParseException("Server block not closed with '}'");
}

//================PARSING DE DIRECTIVAS - SERVER==================

void Config::_parseListenDirective(const std::string &line, ServerConfig &server)
{
    std::string value = _parseValue(line);
    if (value.empty())
        throw ParseException("'listen' directive requires a port number");

    for (size_t i = 0; i < value.size(); i++)
    {
        if (!std::isdigit(value[i]))
            throw ParseException("Invalid port number (non-numeric): " + value);
    }

    int port = std::atoi(value.c_str());
    if (port <= 0 || port > 65535)
        throw ParseException("Invalid port number (must be 1-65535): " + value);

    server.addPort(port);
}

void Config::_parseServerNameDirective(const std::string &line, ServerConfig &server)
{
    std::vector<std::string> names = _parseValues(line);
    if (names.empty())
        throw ParseException("'server_name' directive requires at least one name");

    for (size_t i = 0; i < names.size(); i++)
        server.addServerName(names[i]);
}

void Config::_parseRootDirective(const std::string &line, ServerConfig &server)
{
    std::string value = _parseValue(line);
    if (value.empty())
        throw ParseException("'root' directive requires a path");
    server.setRoot(value);
}

void Config::_parseIndexDirective(const std::string &line, ServerConfig &server)
{
    std::vector<std::string> values = _parseValues(line);
    if (values.empty())
        throw ParseException("'index' directive requires at least one file");
    server.setIndex(values);
}

void Config::_parseMaxBodySizeDirective(const std::string &line, ServerConfig &server)
{
    size_t size = _parseSize(line);
    if (size == 0)
        throw ParseException("'client_max_body_size' must be greater than 0");
    server.setClientMaxBodySize(size);
}

void Config::_parseKeepaliveTimeoutDirective(const std::string &line, ServerConfig &server)
{
    std::string value = _parseValue(line);
    if (value.empty())
        throw ParseException("'keepalive_timeout' directive requires a value in seconds");

    for (size_t i = 0; i < value.size(); i++)
    {
        if (!std::isdigit(value[i]))
            throw ParseException("Invalid keepalive_timeout (non-numeric): " + value);
    }

    long seconds = std::atol(value.c_str());
    if (seconds < 0)
        throw ParseException("keepalive_timeout must be >= 0: " + value);

    server.setKeepaliveTimeout(static_cast<size_t>(seconds));
}

void Config::_parseErrorPageDirective(const std::string &line, ServerConfig &server)
{
    std::vector<std::string> values = _parseValues(line);
    if (values.size() < 2)
        throw ParseException("'error_page' requires at least one error code and a page path");

    std::string page = values.back();
    for (size_t i = 0; i < values.size() - 1; i++)
    {
        for (size_t c = 0; c < values[i].size(); c++)
        {
            if (!std::isdigit(values[i][c]))
                throw ParseException("Invalid HTTP error code (non-numeric): " + values[i]);
        }
        int code = std::atoi(values[i].c_str());
        if (code < 100 || code > 599)
            throw ParseException("Invalid HTTP error code (must be 100-599): " + values[i]);
        server.addErrorPage(code, page);
    }
}

//================PARSING DE DIRECTIVAS - LOCATION================

Location Config::_parseLocationBlock(std::ifstream &file, const std::string &firstLine)
{
    Location loc;

    std::string path = _extractLocationPath(firstLine);
    if (path.empty())
        throw ParseException("'location' directive requires a path");
    if (path[0] != '/')
        throw ParseException("Location path must start with '/': " + path);
    loc.setPath(path);

    // If the first line doesn't contain '{', look for it on the next line
    if (firstLine.find('{') == std::string::npos)
    {
        std::string brace;
        if (!std::getline(file, brace))
            throw ParseException("Unexpected end of file in location block");
        brace = _trim(brace);
        if (brace != "{")
            throw ParseException("Expected '{' after location path, got: " + brace);
    }

    std::string line;
    while (std::getline(file, line))
    {
        line = _trim(line);

        if (line.empty() || line[0] == '#')
            continue;

        if (line == "}")
            return loc;

        if (line.find("root") == 0)
        {
            std::string val = _parseValue(line);
            if (val.empty())
                throw ParseException("'root' directive in location requires a path");
            loc.setRoot(val);
        }
        else if (line.find("index") == 0)
        {
            std::string val = _parseValue(line);
            if (val.empty())
                throw ParseException("'index' directive in location requires a file");
            loc.setIndex(val);
        }
        else if (line.find("allow_methods") == 0)
            _parseAllowMethodsDirective(line, loc);
        else if (line.find("autoindex") == 0)
            _parseAutoIndexDirective(line, loc);
        else if (line.find("return") == 0)
            _parseReturnDirective(line, loc);
        else if (line.find("cgi_pass") == 0)
            _parseCgiPassDirective(line, loc);
        else if (line.find("upload_store") == 0)
            _parseUpLoadStoreDirective(line, loc);
        else if (line.find("client_max_body_size") == 0)
        {
            size_t size = _parseSize(line);
            if (size == 0)
                throw ParseException("'client_max_body_size' in location must be greater than 0");
            loc.setClientMaxBodySize(size);
        }
        else
            throw ParseException("Unknown directive in location block: " + line);
    }
    throw ParseException("Location block not closed with '}'");
}

void Config::_parseAllowMethodsDirective(const std::string &line, Location &loc)
{
    std::vector<std::string> methods = _parseValues(line);
    if (methods.empty())
        throw ParseException("'allow_methods' directive requires at least one method");

    for (size_t i = 0; i < methods.size(); i++)
    {
        if (methods[i] != "GET" && methods[i] != "POST" && methods[i] != "DELETE" && methods[i] != "PUT" && methods[i] != "HEAD")
            throw ParseException("Invalid HTTP method: " + methods[i]);
    }
    loc.setAllowedMethods(methods);
}

void Config::_parseAutoIndexDirective(const std::string &line, Location &loc)
{
    loc.setAutoindex(_parseBoolean(line));
}

void Config::_parseReturnDirective(const std::string &line, Location &loc)
{
    std::vector<std::string> values = _parseValues(line);
    if (values.size() != 2)
        throw ParseException("'return' directive requires a status code and URL");

    for (size_t c = 0; c < values[0].size(); c++)
    {
        if (!std::isdigit(values[0][c]))
            throw ParseException("Invalid redirect code (non-numeric): " + values[0]);
    }
    int code = std::atoi(values[0].c_str());
    if (code < 300 || code > 399)
        throw ParseException("Invalid redirect code (must be 300-399): " + values[0]);

    loc.setRedirect(code, values[1]);
}

void Config::_parseCgiPassDirective(const std::string &line, Location &loc)
{
    std::vector<std::string> values = _parseValues(line);
    if (values.size() != 2)
        throw ParseException("'cgi_pass' directive requires an extension and a binary path (e.g. cgi_pass .py /usr/bin/python3)");

    const std::string &ext = values[0];
    const std::string &binary = values[1];

    if (ext.empty() || ext[0] != '.')
        throw ParseException("CGI extension must start with '.': " + ext);
    if (binary.empty() || binary[0] != '/')
        throw ParseException("CGI binary path must be absolute: " + binary);

    loc.addCgiPass(ext, binary);
}

void Config::_parseUpLoadStoreDirective(const std::string &line, Location &loc)
{
    std::string value = _parseValue(line);
    if (value.empty())
        throw ParseException("'upload_store' directive requires a path");
    loc.setUploadStore(value);
}

//=====================FUNCOES AUXILIARES==========================

std::string Config::_trim(const std::string &str) const
{
    size_t start = 0;
    while (start < str.size() && std::isspace(str[start]))
        start++;

    if (start == str.size())
        return "";

    size_t end = str.size() - 1;
    while (end > start && std::isspace(str[end]))
        end--;

    return str.substr(start, end - start + 1);
}

std::string Config::_parseValue(const std::string &line) const
{
    // "directive value;" → "value"
    size_t start = 0;

    // Skip the directive keyword
    while (start < line.size() && !std::isspace(line[start]))
        start++;
    // Skip whitespace after keyword
    while (start < line.size() && std::isspace(line[start]))
        start++;

    if (start >= line.size())
        return "";

    std::string value = line.substr(start);

    // Remove trailing semicolon
    if (!value.empty() && value[value.size() - 1] == ';')
        value = value.substr(0, value.size() - 1);

    return _trim(value);
}

std::vector<std::string> Config::_parseValues(const std::string &line) const
{
    // "directive val1 val2 val3;" → ["val1", "val2", "val3"]
    std::string raw = _parseValue(line);
    std::vector<std::string> values;
    std::istringstream iss(raw);
    std::string token;

    while (iss >> token)
        values.push_back(token);

    return values;
}

size_t Config::_parseSize(const std::string &line) const
{
    std::string value = _parseValue(line);
    if (value.empty())
        return 0;

    size_t multiplier = 1;
    char suffix = value[value.size() - 1];

    if (suffix == 'K' || suffix == 'k')
        multiplier = 1024;
    else if (suffix == 'M' || suffix == 'm')
        multiplier = 1024 * 1024;
    else if (suffix == 'G' || suffix == 'g')
        multiplier = 1024UL * 1024 * 1024;

    if (multiplier > 1)
        value = value.substr(0, value.size() - 1);

    long num = std::atol(value.c_str());
    if (num <= 0)
        return 0;

    return static_cast<size_t>(num) * multiplier;
}

std::string Config::_extractLocationPath(const std::string &line) const
{
    // "location /path {" → "/path"
    // "location /path{" → "/path"
    std::string work = line;

    // Remove "location" prefix
    size_t pos = work.find("location");
    if (pos == std::string::npos)
        return "";

    work = work.substr(pos + 8); // skip "location"
    work = _trim(work);

    // Remove trailing '{' if present
    size_t bracePos = work.find('{');
    if (bracePos != std::string::npos)
        work = work.substr(0, bracePos);

    return _trim(work);
}

bool Config::_parseBoolean(const std::string &line) const
{
    std::string value = _parseValue(line);
    if (value == "on" || value == "true" || value == "1")
        return true;
    if (value == "off" || value == "false" || value == "0")
        return false;
    throw ParseException("Invalid boolean value: '" + value + "' (expected 'on' or 'off')");
}

//=============================VALIDACAO==========================

void Config::_validate() const
{
    for (size_t i = 0; i < _servers.size(); i++)
    {
        const ServerConfig &server = _servers[i];

        // 1. Cada server deve ter pelo menos uma porta (listen)
        if (server.getPorts().empty())
        {
            std::ostringstream oss;
            oss << "Server block #" << (i + 1) << " must have at least one 'listen' directive";
            throw ParseException(oss.str());
        }

        // 2. Validar range das portas
        const std::vector<int> &ports = server.getPorts();
        for (size_t p = 0; p < ports.size(); p++)
        {
            if (ports[p] <= 0 || ports[p] > 65535)
            {
                std::ostringstream oss;
                oss << "Invalid port " << ports[p] << " in server block #" << (i + 1);
                throw ParseException(oss.str());
            }
        }

        // 3. Root não pode estar vazio
        if (server.getRoot().empty())
        {
            std::ostringstream oss;
            oss << "Server block #" << (i + 1) << " must have a 'root' directive";
            throw ParseException(oss.str());
        }

        // 4. Validar locations
        const std::vector<Location> &locations = server.getLocation();
        for (size_t j = 0; j < locations.size(); j++)
        {
            const Location &loc = locations[j];

            // Path deve começar com '/'
            if (loc.getPath().empty() || loc.getPath()[0] != '/')
            {
                std::ostringstream oss;
                oss << "Location path must start with '/' in server block #" << (i + 1)
                    << ": " << loc.getPath();
                throw ParseException(oss.str());
            }

            // Validar redirect codes
            if (loc.hasRedirect())
            {
                int code = loc.getRedirect().first;
                if (code < 300 || code > 399)
                {
                    std::ostringstream oss;
                    oss << "Invalid redirect code " << code << " in location '"
                        << loc.getPath() << "'";
                    throw ParseException(oss.str());
                }
            }

            // Validar CGI pass: extensão e binário não podem estar vazios
            const std::map<std::string, std::string> &cgi = loc.getCgiPass();
            for (std::map<std::string, std::string>::const_iterator it = cgi.begin();
                 it != cgi.end(); ++it)
            {
                if (it->first.empty() || it->first[0] != '.')
                {
                    throw ParseException("CGI extension must start with '.' in location '" + loc.getPath() + "'");
                }
                if (it->second.empty())
                {
                    throw ParseException("CGI binary path is empty for extension '" + it->first + "' in location '" + loc.getPath() + "'");
                }
            }
        }
    }

    // 5. Verificar portas duplicadas com mesmo server_name
    for (size_t i = 0; i < _servers.size(); i++)
    {
        for (size_t j = i + 1; j < _servers.size(); j++)
        {
            const std::vector<int> &ports_i = _servers[i].getPorts();
            const std::vector<int> &ports_j = _servers[j].getPorts();

            for (size_t pi = 0; pi < ports_i.size(); pi++)
            {
                for (size_t pj = 0; pj < ports_j.size(); pj++)
                {
                    if (ports_i[pi] == ports_j[pj])
                    {
                        const std::vector<std::string> &names_i = _servers[i].getServerNames();
                        const std::vector<std::string> &names_j = _servers[j].getServerNames();

                        // Ambos sem server_name na mesma porta = conflito
                        if (names_i.empty() && names_j.empty())
                        {
                            std::ostringstream oss;
                            oss << "Duplicate server blocks on port " << ports_i[pi]
                                << " without distinct server_name";
                            throw ParseException(oss.str());
                        }

                        // Verificar nomes sobrepostos
                        for (size_t ni = 0; ni < names_i.size(); ni++)
                        {
                            for (size_t nj = 0; nj < names_j.size(); nj++)
                            {
                                if (names_i[ni] == names_j[nj])
                                {
                                    std::ostringstream oss;
                                    oss << "Duplicate server_name '" << names_i[ni]
                                        << "' on port " << ports_i[pi];
                                    throw ParseException(oss.str());
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}