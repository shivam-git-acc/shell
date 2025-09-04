#include"builtin.h"
#include <iostream>
#include <vector>
#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>

// Recursive helper: returns true if 'target' exists in 'dir_path'
bool recursive_search(const std::string& dir_path, const std::string& target) {
    DIR* dir = opendir(dir_path.c_str());
    if (!dir) {
        // Permission denied or directory not accessible
        std::cerr << "search: cannot open directory '" << dir_path << "': Permission denied\n";
        return false;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        std::string name = entry->d_name;
        std::string full_path = dir_path + "/" + name;

        // Match found?
        if (name == target) {
            closedir(dir);
            return true;
        }

        // Use stat() to check if it's a directory
        struct stat st;
        if (stat(full_path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
            if (recursive_search(full_path, target)) {
                closedir(dir);
                return true;
            }
        }
    }

    closedir(dir);
    return false;
}

// search command implementation
void builtin_search(std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::cout << "Usage: search <filename>\n";
        return;
    }

    std::string target = args[1];

    // Start search from current directory
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) == nullptr) {
        perror("getcwd");
        std::cout << "False\n";
        return;
    }

    bool found = recursive_search(std::string(cwd), target);

    std::cout << (found ? "True" : "False") << std::endl;
}
