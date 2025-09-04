#include <iostream>
#include <vector>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include"external.h"

// -----------------------------------
// Extract redirection details from args
// -----------------------------------


std::vector<std::string> preprocessArgs(std::vector<std::string>& args) {
    std::vector<std::string> result;

    for (const auto& arg : args) {
        size_t i = 0;
        while (i < arg.size()) {
            if (arg[i] == '<') {
                result.push_back("<");
                i++;
            } 
            else if (arg[i] == '>') {
                if (i + 1 < arg.size() && arg[i+1] == '>') {
                    result.push_back(">>");
                    i += 2;
                } else {
                    result.push_back(">");
                    i++;
                }
            } 
            else if (arg[i] == '|') {
                result.push_back("|");
                i++;
            } 
            else if (arg[i] == '&') {
                result.push_back("&");
                i++;
            } 
            else {
                // collect normal characters until a special symbol is found
                size_t start = i;
                while (i < arg.size() && 
                       arg[i] != '<' && arg[i] != '>' && 
                       arg[i] != '|' && arg[i] != '&') {
                    i++;
                }
                result.push_back(arg.substr(start, i - start));
            }
        }
    }

    return result;
}


/*std::vector<std::string> preprocessArgs(std::vector<std::string>& args) {
    std::vector<std::string> result;

    for (const auto& arg : args) {
        size_t i = 0;
        while (i < arg.size()) {
            if (arg[i] == '<') {
                result.push_back("<");
                i++;
            } else if (arg[i] == '>') {
                if (i + 1 < arg.size() && arg[i+1] == '>') {
                    result.push_back(">>");
                    i += 2;
                } else {
                    result.push_back(">");
                    i++;
                }
            } else {
                // collect normal characters until a redirection symbol is found
                size_t start = i;
                while (i < arg.size() && arg[i] != '<' && arg[i] != '>') {
                    i++;
                }
                result.push_back(arg.substr(start, i - start));
            }
        }
    }

    return result;
}
*/
void extractRedirections(std::vector<std::string>& args,std::string& input_file,std::string& output_file,bool& append)
{

    // --- Step 1: preprocess args to split redirection operators ---
    std::vector<std::string> args_clean;
    args_clean=preprocessArgs(args);
    args.swap(args_clean);

    input_file.clear();
    output_file.clear();
    append = false;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "<" && i + 1 < args.size()) {
            input_file = args[i + 1];
            args[i].clear();
            args[i + 1].clear();
            i++;
        } else if (args[i] == ">" && i + 1 < args.size()) {
            output_file = args[i + 1];
            append = false;
            args[i].clear();
            args[i + 1].clear();
            i++;
        } else if (args[i] == ">>" && i + 1 < args.size()) {
            output_file = args[i + 1];
            append = true;
            args[i].clear();
            args[i + 1].clear();
            i++;
        }
    }

    // Remove cleared args
    std::vector<std::string> filtered;
    for (auto& arg : args) {
        if (!arg.empty()) filtered.push_back(arg);
    }
    args.swap(filtered);
}

// -----------------------------------
// Setup file redirections inside child
// -----------------------------------
bool setupRedirections(const std::string& input_file,
                       const std::string& output_file,
                       bool append) {
    if (!input_file.empty()) {
        int fd_in = open(input_file.c_str(), O_RDONLY);
        if (fd_in < 0) {
            perror("open input");
            return false;
        }
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);
    }

    if (!output_file.empty()) {
        int flags = O_WRONLY | O_CREAT;
        flags |= (append ? O_APPEND : O_TRUNC);
        int fd_out = open(output_file.c_str(), flags, 0644);
        if (fd_out < 0) {
            perror("open output");
            return false;
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }

    return true;
}

// -----------------------------------
// Execute external command
// -----------------------------------
/*void external_command(std::vector<std::string> args, bool isBackground) {
    std::string input_file, output_file;
    bool append;

    // Extract redirections before fork
    extractRedirections(args, input_file, output_file, append);

    if (args.empty()) return;

    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        if (!setupRedirections(input_file, output_file, append)) {
            exit(1);
        }

        // Build argv
        std::vector<char*> argv;
        for (auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        perror("execvp");
        exit(1);
    } else if (pid > 0) {
        if (!isBackground) {
            waitpid(pid, nullptr, 0);
        } else {
            std::cout << "Started background job PID " << pid << "\n";
        }
    } else {
        perror("fork");
    }
}*/
