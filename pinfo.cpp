#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <iostream>
#include <vector>
#include <string>

// Helper: Read a line from file and extract value after colon
std::string getValueFromStatus(const std::string& filename, const std::string& key) {
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        if (line.find(key) == 0) {
            size_t colon = line.find(':');
            size_t value_start = line.find_first_not_of(" \t", colon + 1);
            if (value_start != std::string::npos) {
                return line.substr(value_start);
            }
        }
    }
    return "N/A";
}

// Helper: Get executable path using readlink
std::string getExecutablePath(pid_t pid, const std::string& shellHome) {
    char link_path[64];
    char buffer[1024];

    sprintf(link_path, "/proc/%d/exe", pid);
    ssize_t len = readlink(link_path, buffer, sizeof(buffer) - 1);
    if (len != -1) {
        buffer[len] = '\0';

        // Replace shellHome with ~ if applicable
        std::string exe_path(buffer);
        if (exe_path.find(shellHome) == 0) {
            return "~" + exe_path.substr(shellHome.length());
        }
        return exe_path;
    }
    return "N/A";
}

// pinfo implementation
void builtin_pinfo( std::vector<std::string>& args, const std::string& shellHome) {
    pid_t target_pid;

    if (args.size() == 1) {
        // pinfo → self
        target_pid = getpid();
    } else if (args.size() == 2) {
        // pinfo <pid>
        std::string pid_str = args[1];
        char* end;
        long pid = strtol(pid_str.c_str(), &end, 10);
        if (*end != '\0' || pid <= 0) {
            std::cout << "pinfo: invalid PID\n";
            return;
        }
        target_pid = (pid_t)pid;
    } else {
        std::cout << "Usage: pinfo [PID]\n";
        return;
    }

    // Build /proc/<pid>/status path
    char status_path[128];
    sprintf(status_path, "/proc/%d/status", target_pid);

    std::ifstream status_file(status_path);
    if (!status_file) {
        std::cout << "pinfo: process " << target_pid << " does not exist or insufficient permissions.\n";
        return;
    }

    // Extract State and VmSize
    std::string state = getValueFromStatus(status_path, "State");
    std::string vm_size = getValueFromStatus(status_path, "VmSize");

    // Extract single status char (first char after "State:")
    char status_char = state.empty() ? 'U' : state[0];

    // Check foreground process group
    bool is_foreground = false;
    pid_t shell_pgid = getpgrp();
    pid_t proc_pgid = getpgid(target_pid);
    if (proc_pgid == shell_pgid) {
        is_foreground = true;
    }

    std::string final_status(1, status_char);
    if (is_foreground) {
        final_status += "+";
    }

    // Get executable path
    std::string exe_path = getExecutablePath(target_pid, shellHome);

    // Output (assignment format)
    std::cout << "pid -- " << target_pid << "\n";
    std::cout << "Process Status -- " << final_status << "\n";
    std::cout << "memory -- " << vm_size << "\n";
    std::cout << "Executable Path -- " << exe_path << std::endl;
}
