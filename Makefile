# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: taguinal <marvin@42.fr>                    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/11/27 20:58:24 by taguinal          #+#    #+#              #
#    Updated: 2025/12/08 17:48:37 by taguinal         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

H=src/headers
S=src

NAME=webserv

SRCS= ${S}/core/SocketEpoll.cpp ${S}/core/WebServer.cpp ${S}/core/WebRequest.cpp ${S}/core/WebResponse.cpp \
      ${S}/main.cpp ${S}/utils/error.cpp ${S}/utils/utils.cpp \
      ${S}/cgi/CGIExecutor.cpp ${S}/cgi/CGIHandler.cpp ${S}/parsing/Config.cpp ${S}/parsing/ServerConfig.cpp ${S}/parsing/Location.cpp

HEADERS= ${H}/SocketEpoll.hpp ${H}/WebServer.hpp ${H}/WebRequest.hpp ${H}/WebResponse.hpp \
         ${S}/cgi/CGIExecutor.hpp ${S}/cgi/CGIHandler.hpp ${H}/Config.hpp ${H}/ServerConfig.hpp ${H}/Location.hpp

OBJS=${SRCS:.cpp=.o}

CXXFLAGS= -Wall -Wextra -Werror -std=c++98

CXX= c++

all: ${NAME}

${NAME}: ${OBJS}
	${CXX} ${CXXFLAGS} ${OBJS} -o ${NAME}

${OBJS}: ${HEADERS}

clean:
	rm -rf ${OBJS}
fclean: clean
	rm -rf ${NAME}
re: fclean all
