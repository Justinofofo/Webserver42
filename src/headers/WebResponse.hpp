/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebResponse.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/28 00:34:23 by taguinal          #+#    #+#             */
/*   Updated: 2025/11/28 08:06:30 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef WEBRESPONSE_HPP
# define WEBRESPONSE_HPP

# include <map>
# include <iostream>
# include "WebRequest.hpp" 
# include "HttpStatus.hpp"

class WebResponse {
	private:
		std::string	body;
		std::map<std::string, std::string> headers;
    std::string response;
    WebRequest  *req;
    bool connection;
    std::string _root;
    std::string _index;
    std::string _locationPath;
    bool _autoindex;
    int _statusCode;
    std::map<int, std::string> _errorPages;
    std::string _serverRoot;

    std::string _getMimeType(const std::string& path) const;
    std::string _getExtension(const std::string& path) const;
    std::string _resolvePath(const std::string& urlPath) const;
    bool _isDirectory(const std::string& path) const;
    std::string _buildAutoindexPage(const std::string& dirPath, const std::string& urlPath) const;

	public:
		WebResponse();
		WebResponse(const WebResponse& copy);
		WebResponse& operator=(const WebResponse& other);
    void  buildResponse(const int typeResponse, const std::string name);
    void  setRequest(WebRequest& req);
    void  setRoot(const std::string& root);
    void  setIndex(const std::string& index);
    void  setLocationPath(const std::string& path);
    void  setAutoindex(bool value);
    void  sendRequest(int fd);
		~WebResponse();
		void	build();
		void	send_chunk(int fd);
    void  buildError(const int typeError, const std::string name);
    void  buildError405(const std::vector<std::string>& allowedMethods);
    void  buildRedirect(int code, const std::string& url);
    void  buildDeleteResponse();
    void  buildCGIResponse(const std::string& rawResponse, int statusCode);
    void  sendResponse(int fd);
    bool  getCon();
    int   getStatusCode() const;
    size_t getResponseSize() const;
    void  setErrorPages(const std::map<int, std::string>& pages, const std::string& serverRoot);
    bool  isResponseReady() const;
};

#endif
