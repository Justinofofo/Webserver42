/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CGIExecutor.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:28:41 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:28:42 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "CGIExecutor.hpp"
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/epoll.h>
#include <signal.h>
#include <cstring>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <stdexcept>


CGIExecutor::CGIExecutor(const std::string& scriptPath,
                         const std::string& interpreter,
                         const std::vector<std::string>& env)
    : _pid(-1), _scriptPath(scriptPath), _interpreter(interpreter), 
      _envp(NULL), _executed(false), _childExitCode(-1), _childWaited(false) {
    _pipeIn[0] = -1;
    _pipeIn[1] = -1;
    _pipeOut[0] = -1;
    _pipeOut[1] = -1;
    
    _envp = vectorToCharArray(env);
}

CGIExecutor::~CGIExecutor() {
    closePipes();
    freeCharArray(_envp);
}

char** CGIExecutor::vectorToCharArray(const std::vector<std::string>& vec) {
    char** arr = new char*[vec.size() + 1];
    for (size_t i = 0; i < vec.size(); ++i) {
        arr[i] = new char[vec[i].length() + 1];
        std::strcpy(arr[i], vec[i].c_str());
    }
    arr[vec.size()] = NULL;
    return arr;
}

void CGIExecutor::freeCharArray(char** arr) {
    if (!arr)
        return;
    for (int i = 0; arr[i] != NULL; ++i)
        delete[] arr[i];
    delete[] arr;
}

void CGIExecutor::closePipes() {
    if (_pipeIn[0] != -1) close(_pipeIn[0]);
    if (_pipeIn[1] != -1) close(_pipeIn[1]);
    if (_pipeOut[0] != -1) close(_pipeOut[0]);
    if (_pipeOut[1] != -1) close(_pipeOut[1]);
    
    _pipeIn[0] = _pipeIn[1] = -1;
    _pipeOut[0] = _pipeOut[1] = -1;
}


void CGIExecutor::execute(const std::string& bodyFilePath) {
    if (_executed)
        throw std::runtime_error("CGI already executed");
    
    bool useBodyFile = !bodyFilePath.empty();
    
    // Only create input pipe if we don't have a body file
    if (!useBodyFile) {
        if (pipe(_pipeIn) < 0) {
            throw std::runtime_error("Failed to create input pipe");
        }
    }
    
    if (pipe(_pipeOut) < 0) {
        if (!useBodyFile)
            closePipes();
        throw std::runtime_error("Failed to create output pipe");
    }
    
    _pid = fork();
    if (_pid < 0) {
        closePipes();
        throw std::runtime_error("Fork failed");
    }
    
    if (_pid == 0) {
        // Child process
        close(_pipeOut[0]);
        
        if (useBodyFile) {
            // Open the temp file and redirect it to stdin
            int bodyFd = open(bodyFilePath.c_str(), O_RDONLY);
            if (bodyFd < 0) {
                std::cerr << "Failed to open body file: " << bodyFilePath << std::endl;
                exit(1);
            }
            if (dup2(bodyFd, STDIN_FILENO) < 0) {
                std::cerr << "dup2 failed for body file" << std::endl;
                close(bodyFd);
                exit(1);
            }
            close(bodyFd);
        } else {
            close(_pipeIn[1]);
            if (dup2(_pipeIn[0], STDIN_FILENO) < 0) {
                std::cerr << "dup2 failed in child" << std::endl;
                exit(1);
            }
            close(_pipeIn[0]);
        }
        
        if (dup2(_pipeOut[1], STDOUT_FILENO) < 0) {
            std::cerr << "dup2 failed in child" << std::endl;
            exit(1);
        }
        close(_pipeOut[1]);
        
        std::string scriptBaseName = _scriptPath;
        {
            std::string dir = _scriptPath;
            size_t lastSlash = dir.find_last_of('/');
            if (lastSlash != std::string::npos) {
                dir = dir.substr(0, lastSlash);
                scriptBaseName = _scriptPath.substr(lastSlash + 1);
                if (!dir.empty())
                    chdir(dir.c_str());
            }
        }

        char* argv[3];
        argv[0] = new char[_interpreter.length() + 1];
        argv[1] = new char[scriptBaseName.length() + 1];
        std::strcpy(argv[0], _interpreter.c_str());
        std::strcpy(argv[1], scriptBaseName.c_str());
        argv[2] = NULL;
        
        execve(_interpreter.c_str(), argv, _envp);
        
        std::cerr << "execve failed: " << strerror(errno) << std::endl;
        delete[] argv[0];
        delete[] argv[1];
        exit(1);
    }
    
    close(_pipeOut[1]);
    _pipeOut[1] = -1;
    
    if (useBodyFile) {
    } else {
        close(_pipeIn[0]);
        _pipeIn[0] = -1;
    }
    
    _executed = true;
}

void CGIExecutor::writeBody(const std::string& body) {
    if (!_executed)
        throw std::runtime_error("CGI not executed yet");
    
    if (body.empty()) {
        close(_pipeIn[1]);
        _pipeIn[1] = -1;
        return;
    }
    
    size_t written = 0;
    const char* data = body.c_str();
    size_t total = body.length();
    
    while (written < total) {
        ssize_t n = write(_pipeIn[1], data + written, total - written);
        if (n < 0) {
            break;
        }
        written += n;
    }
    
    close(_pipeIn[1]);
    _pipeIn[1] = -1;
}


std::string CGIExecutor::readOutput(int timeoutSec) {
    if (!_executed)
        throw std::runtime_error("CGI not executed yet");
    
    int flags = fcntl(_pipeOut[0], F_GETFL, 0);
    fcntl(_pipeOut[0], F_SETFL, flags | O_NONBLOCK);
    
    std::string output;
    char buffer[4096];
    struct pollfd pfd;
    pfd.fd = _pipeOut[0];
    pfd.events = POLLIN;
    
    time_t startTime = time(NULL);
    
    while (true) {
        if (time(NULL) - startTime > timeoutSec) {
            kill(_pid, SIGKILL);
            throw std::runtime_error("CGI timeout");
        }
        
        int ret = poll(&pfd, 1, 1000);
        
        if (ret < 0) {
            throw std::runtime_error("Poll failed");
        }
        
        if (ret == 0) {
            int status;
            pid_t result = waitpid(_pid, &status, WNOHANG);
            if (result > 0) {
                _childWaited = true;
                if (WIFEXITED(status))
                    _childExitCode = WEXITSTATUS(status);
                else if (WIFSIGNALED(status))
                    _childExitCode = 128 + WTERMSIG(status);
                else
                    _childExitCode = -1;
                while (true) {
                    ssize_t n = read(_pipeOut[0], buffer, sizeof(buffer));
                    if (n <= 0)
                        break;
                    output.append(buffer, n);
                }
                break;
            }
            continue;
        }
        
        if (pfd.revents & (POLLERR | POLLHUP)) {
            break;
        }
        
        if (pfd.revents & POLLIN) {
            ssize_t n = read(_pipeOut[0], buffer, sizeof(buffer));
            if (n < 0) {
                throw std::runtime_error("Read from CGI failed");
            }
            if (n == 0) {
                break;
            }
            output.append(buffer, n);
        }
    }
    
    close(_pipeOut[0]);
    _pipeOut[0] = -1;
    
    return output;
}


int CGIExecutor::waitForChild() {
    if (_pid < 0)
        return -1;

    if (_childWaited)
        return _childExitCode;
    
    int status;
    if (waitpid(_pid, &status, 0) < 0)
        return -1;

    _childWaited = true;
    if (WIFEXITED(status)) {
        _childExitCode = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        _childExitCode = 128 + WTERMSIG(status);
    } else {
        _childExitCode = -1;
    }
    return _childExitCode;
}
