/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   WebRequest.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: taguinal <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/28 00:20:45 by taguinal          #+#    #+#             */
/*   Updated: 2025/12/17 13:20:52 by taguinal         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef WEBREQUEST_HPP
# define WEBREQUEST_HPP

# include <iostream>
# include <map>
# include <vector>

enum METHOD{
	GET = 1,
	POST = 2,
	DELETE = 3
};

#define CHUNKED 7
#define LENGTH 8

class WebRequest{
	private:
		int method;
    std::string version;
    std::vector<std::string> head;
    std::string body;
    std::vector<char> buffer_tmp;
    size_t  size_read;
    size_t lengthC;
    bool waitEnd;
    std::string bodyC;
    std::string buffer;
    std::string bodyTmpFilePath;
    int typeRequest;
    int  complet;
	public:
		std::map<std::string, std::string> headers;
		std::string path;
		std::string buffer_read;
		WebRequest();
		WebRequest(const WebRequest& copy);
		WebRequest& operator=(const WebRequest& other);
		~WebRequest();
		int	parse(const std::string& line);
		std::string	findHeader(std::string& req, const std::string& found);
		void  request(int fd);
		bool	checkHeader(const std::string& req);
		int	findMethod(const std::string& req);
    int headersRequired(std::string line);
    void setHeaders(std::string line);
    void  RequestBodyP(int fd);
    void  RequestBodyC(int fd);
    std::string popNextLine(std::string& buffer);
    bool checksBody();
		int isComplet();
    int getTypeRequest();
    size_t getLength();
    int host();
    int getMethod();
    void  clear();
    void  disable_write(int fd);
    void  enable_write(int fd);
    std::string extrairLinha(std::string& texto);
    bool isCGIRequest() const;
    std::string getCGIInterpreter() const;
    std::string getQueryString() const;
    std::string getMethodString() const;
    std::string getBody() const;
    std::string getBodyFilePath() const;
    void writeBodyToTmpFile();
    void cleanupTmpFile();
};

#endif
