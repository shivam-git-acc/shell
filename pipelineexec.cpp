// pipeline.cpp
#include "pipelines.h"
#include "external.h"
#include"builtin.h"
#include <unistd.h>
#include <sys/wait.h>
#include <iostream>
#include <cstring>
#include <fcntl.h>   // for open()

void executePipeline(const Pipeline& pipeline) {
    size_t n = pipeline.commands.size();
    if (n <= 1) return;  // single commands are handled outside

    // Create n-1 pipes
    std::vector<int> pipefds(2 * (n - 1));
    for (size_t i = 0; i < n - 1; ++i) {
        if (pipe(&pipefds[i * 2]) < 0) {
            perror("pipe");
            return;
        }
    }

    // Fork and execute each command
    for (size_t i = 0; i < n; ++i) {
        pid_t pid = fork();
        if (pid == 0) {
            // ----- Child process -----

            // Input: from previous pipe
            if (i > 0) {
                dup2(pipefds[(i - 1) * 2], STDIN_FILENO);
            }

            // Output: to next pipe
            if (i < n - 1) {
                dup2(pipefds[i * 2 + 1], STDOUT_FILENO);
            }

            // Close all pipe fds
            for (size_t j = 0; j < pipefds.size(); ++j) {
                close(pipefds[j]);
            }

            // Apply input redirection (first command only)
            std::vector<std::string> args = pipeline.commands[i];
            if (i == 0 && !pipeline.inputFile.empty()) {
                int fd = open(pipeline.inputFile.c_str(), O_RDONLY);
                if (fd < 0) {
                    perror(("Error opening input file: " + pipeline.inputFile).c_str());
                    exit(1);
                }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }

            // Apply output redirection (last command only)
            if (i == n - 1 && !pipeline.outputFile.empty()) {
                int flags = O_WRONLY | O_CREAT | (pipeline.appendOutput ? O_APPEND : O_TRUNC);
                int fd = open(pipeline.outputFile.c_str(), flags, 0644);
                if (fd < 0) {
                    perror(("Error opening output file: " + pipeline.outputFile).c_str());
                    exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            // Run command: builtin or external
            if (isBuiltinCommand(args)) {
                //runBuiltinCommand(args);
                exit(0);
            } else {
                std::vector<char*> cargs;
                for (auto &arg : args) {
                    cargs.push_back(const_cast<char*>(arg.c_str()));
                }
                cargs.push_back(nullptr);  // NULL-terminate the array

                execvp(cargs[0], cargs.data());
                //execvp(args[0].c_str(), const_cast<char* const*>(args.data()));
                perror(("execvp failed: " + args[0]).c_str());
                exit(1);
            }
        } else if (pid < 0) {
            perror("fork");
            return;
        }
        // Parent: just continues to fork the next command
    }

    // Parent: close all pipe fds
    for (size_t i = 0; i < pipefds.size(); ++i) {
        close(pipefds[i]);
    }

    // Wait for all children if foreground
    if (!pipeline.isBackground) {
        for (size_t i = 0; i < n; ++i) {
            wait(nullptr);
        }
    } else {
        std::cout << "Background pipeline started\n";
    }
}

bool parsePipeline(std::vector<std::string>& args, Pipeline& pipeline) {
   std::cout<<"came"<<"Fdefedfdfg";
    // std::vector<std::string> args_clean;
    // args_clean=preprocessArgs(args);

    // args.swap(args_clean);
    std::cout<<"came";
    std::vector<std::string> current_cmd;
    bool in_redirection = false;

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& token = args[i];

        if (token == "|") {
            if (current_cmd.empty()) {
                std::cout << "Syntax error: empty command before '|'\n";
                return false;
            }
            pipeline.commands.push_back(current_cmd);
            current_cmd.clear();
        } else if (token == "<") {
            if (i + 1 >= args.size()) {
                std::cout << "Invalid input redirection\n";
                return false;
            }
            if (!pipeline.inputFile.empty()) {
                std::cout << "Error: Multiple input files not allowed\n";
                return false;
            }
            pipeline.inputFile = args[++i];
        } else if (token == ">") {
            if (i + 1 >= args.size()) {
                std::cout << "Invalid output redirection\n";
                return false;
            }
            if (!pipeline.outputFile.empty()) {
                std::cout << "Error: Multiple output files not allowed\n";
                return false;
            }
            pipeline.outputFile = args[++i];
            pipeline.appendOutput = false;
        } else if (token == ">>") {
            if (i + 1 >= args.size()) {
                std::cout << "Invalid append redirection\n";
                return false;
            }
            if (!pipeline.outputFile.empty()) {
                std::cout << "Error: Multiple output files not allowed\n";
                return false;
            }
            pipeline.outputFile = args[++i];
            pipeline.appendOutput = true;
        } else {
            current_cmd.push_back(token);
        }
    }

    // Push last command
    if (!current_cmd.empty()) {
        pipeline.commands.push_back(current_cmd);
    } else if (pipeline.commands.empty()) {
        std::cout << "Syntax error: empty command\n";
        return false;
    }

    return true;
}