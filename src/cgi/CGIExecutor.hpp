/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CGIExecutor.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: badriano <badriano@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:25:26 by badriano          #+#    #+#             */
/*   Updated: 2026/03/12 17:25:28 by badriano         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIEXECUTOR_HPP
#define CGIEXECUTOR_HPP

#include <string>
#include <vector>
#include <map>
#include <sys/types.h>

class CGIExecutor {
private:
    int _pipeIn[2];     
    int _pipeOut[2];     
    pid_t _pid;
    std::string _scriptPath;
    std::string _interpreter;
    char** _envp;
    bool _executed;
    int _childExitCode;
    bool _childWaited;
    
    char** vectorToCharArray(const std::vector<std::string>& vec);
    void freeCharArray(char** arr);
    void closePipes();
    
public:
    CGIExecutor(const std::string& scriptPath, 
                const std::string& interpreter,
                const std::vector<std::string>& env);
    
    ~CGIExecutor();
    
    void execute(const std::string& bodyFilePath = "");
    
    void writeBody(const std::string& body);
    
    std::string readOutput(int timeoutSec = 30);
    
    int waitForChild();
    
    pid_t getPid() const { return _pid; }
    
    bool isExecuted() const { return _executed; }

    int releasePipeOut() {
        int fd = _pipeOut[0];
        _pipeOut[0] = -1;
        return fd;
    }

    int getOutputFd() const { return _pipeOut[0]; }
};

#endif
