#include "builtin.h"
#include "globals.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <cstdlib>
#include <climits>
#include <dirent.h>     // Required for opendir, readdir, closedir
#include <sys/stat.h>   // Required for stat, lstat
#include <pwd.h>        // Required for getpwuid
#include <grp.h>        // Required for getgrgid
#include <ctime>        // Required for ctime, strftime
#include <algorithm>    // Required for sort
#include <vector>
#include <string>
#include <iomanip>      // Required for setw, setfill
#include <cerrno>
#include"external.h"       // Required for errno, strerror
#include"History.h"

// Global to track previous directory (since we can't use OLDPWD)
std::string prevDir;

// Helper: Expand ~ to shell home
std::string expandTilde(const std::string& path, const std::string& shellHome) {
    if (path=="~") {
        return shellHome;
    } else if (path.length() > 1 && path[0] == '~' && path[1] == '/') {
        return shellHome + path.substr(1);
    }
    return path;
}



// Helper for ls -l: Get file permissions string
std::string getFilePermissions(mode_t mode) {
    std::string perms = "----------";

    // File type
    if (S_ISDIR(mode)) perms[0] = 'd';
    else if (S_ISLNK(mode)) perms[0] = 'l';
    else if (S_ISCHR(mode)) perms[0] = 'c';
    else if (S_ISBLK(mode)) perms[0] = 'b';
    else if (S_ISFIFO(mode)) perms[0] = 'p';
    else if (S_ISSOCK(mode)) perms[0] = 's';

    // Owner permissions
    if (mode & S_IRUSR) perms[1] = 'r';
    if (mode & S_IWUSR) perms[2] = 'w';
    if (mode & S_IXUSR) perms[3] = 'x';

    // Group permissions
    if (mode & S_IRGRP) perms[4] = 'r';
    if (mode & S_IWGRP) perms[5] = 'w';
    if (mode & S_IXGRP) perms[6] = 'x';

    // Other permissions
    if (mode & S_IROTH) perms[7] = 'r';
    if (mode & S_IWOTH) perms[8] = 'w';
    if (mode & S_IXOTH) perms[9] = 'x';

    // Setuid, Setgid, Sticky bit (optional but common)
    // Note: This modifies the 'x' positions if setuid/setgid/sticky are set
    if (mode & S_ISUID) perms[3] = (mode & S_IXUSR) ? 's' : 'S';
    if (mode & S_ISGID) perms[6] = (mode & S_IXGRP) ? 's' : 'S';
    if (mode & S_ISVTX) perms[9] = (mode & S_IXOTH) ? 't' : 'T';

    return perms;
}

// Helper for ls -l: Format time
std::string formatTime(time_t mtime) {
    char buffer[20]; // Sufficient size for the format
    time_t now = time(nullptr);
    double diff = difftime(now, mtime);

    // If modified within the last 6 months, show month, day, hour:minute
    // Otherwise, show month, day, year
    // This mimics `ls -l` behavior roughly
    if (diff > 6 * 30 * 24 * 60 * 60 || diff < 0) { // Older than 6 months or in the future
         strftime(buffer, sizeof(buffer), "%b %d  %Y", localtime(&mtime));
    } else {
         strftime(buffer, sizeof(buffer), "%b %d %H:%M", localtime(&mtime));
    }
    return std::string(buffer);
}


// ls implementation
void builtin_ls( std::vector<std::string>& args, const std::string& shellHome) {

    bool show_all = false;
    bool long_format = false;
    std::vector<std::string> targets;

    // Parse arguments
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg[0] == '-') {
            for (size_t j = 1; j < arg.length(); ++j) {
                if (arg[j] == 'a') {
                    show_all = true;
                } else if (arg[j] == 'l') {
                    long_format = true;
                } else {
                    std::cerr << "ls: invalid option -- '" << arg[j] << "'\n";
                    // According to spec, we don't need full getopt, but basic error is good
                    return; // Or continue parsing others?
                }
            }
        } else {
            // It's a target (file/dir)
            targets.push_back(expandTilde(arg, shellHome));
        }
    }

    // If no targets specified, default to current directory "."
    if (targets.empty()) {
        targets.push_back(".");
    }

    bool multiple_targets = targets.size() > 1;

    for (const auto& target : targets) {
        struct stat file_stat;
        // Check if target itself is a file or directory
        if (lstat(target.c_str(), &file_stat) == -1) {
            std::cerr << "ls: cannot access '" << target << "': " << strerror(errno) << "\n";
            continue; // Skip this target, process others
        }

        if (S_ISDIR(file_stat.st_mode)) {
            // Target is a directory, list its contents
            if (multiple_targets) {
                std::cout << target << ":\n";
            }

            DIR* dir = opendir(target.c_str());
            if (!dir) {
                std::cerr << "ls: cannot open directory '" << target << "': " << strerror(errno) << "\n";
                if (multiple_targets) std::cout << "\n"; // Separator if multiple
                continue;
            }

            std::vector<std::string> entries;
            struct dirent* entry;
            while ((entry = readdir(dir)) != nullptr) {
                std::string name(entry->d_name);
                // Apply -a flag logic
                if (!show_all && name[0] == '.') {
                    continue; // Skip hidden files/dirs if -a not set
                }
                if (name == "." || name == "..")
                {
                      continue; // skip for now
                }
                  
                entries.push_back(name);
            }
            closedir(dir);

// Sort normally or case-insensitively
            std::sort(entries.begin(), entries.end(),
            [](const std::string& a, const std::string& b) {
                return strcasecmp(a.c_str(), b.c_str()) < 0;
            });

// Now add "." and ".." at the front if -a was requested
            if (show_all) {
                entries.insert(entries.begin(), "..");
                entries.insert(entries.begin(), ".");
            }

            // Print entries
            for (const auto& name : entries) {
                std::string full_path = target + "/" + name;
                if (long_format) {
                     struct stat st;
                     if (lstat(full_path.c_str(), &st) == -1) {
                         std::cerr << "ls: cannot stat '" << full_path << "': " << strerror(errno) << "\n";
                         continue;
                     }
                     // Print -l format
                     std::cout << getFilePermissions(st.st_mode) << " ";

                     // Number of hard links
                     std::cout << std::setw(3) << st.st_nlink << " ";

                     // Owner name
                     struct passwd* pw = getpwuid(st.st_uid);
                     if (pw) {
                         std::cout << std::setw(8) << std::left << pw->pw_name << " ";
                     } else {
                         std::cout << std::setw(8) << std::left << st.st_uid << " ";
                     }

                     // Group name
                     struct group* gr = getgrgid(st.st_gid);
                     if (gr) {
                         std::cout << std::setw(8) << std::left << gr->gr_name << " ";
                     } else {
                         std::cout << std::setw(8) << std::left << st.st_gid << " ";
                     }

                     // File size
                     if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode)) {
                        // For device files, show major/minor numbers
                        // This is simplified, real ls uses major()/minor() macros
                        std::cout << std::setw(8) << ((st.st_rdev >> 8) & 0xff) << "," << std::setw(3) << (st.st_rdev & 0xff) << " ";
                     } else {
                         std::cout << std::setw(8) << st.st_size << " ";
                     }

                     // Modification time
                     std::cout << formatTime(st.st_mtime) << " ";

                     // File name
                     std::cout << name; // TODO: Handle symlinks -> target?

                     std::cout << "\n";
                } else {
                    // Simple format
                    std::cout << name << "\n";
                }
            }

            if (multiple_targets) {
                std::cout << "\n"; // Separator between directories
            }

        } else {
            // Target is a file
            if (long_format) {
                // Print -l format for the single file
                std::cout << getFilePermissions(file_stat.st_mode) << " ";
                std::cout << std::setw(3) << file_stat.st_nlink << " ";

                struct passwd* pw = getpwuid(file_stat.st_uid);
                if (pw) {
                    std::cout << std::setw(8) << std::left << pw->pw_name << " ";
                } else {
                    std::cout << std::setw(8) << std::left << file_stat.st_uid << " ";
                }

                struct group* gr = getgrgid(file_stat.st_gid);
                if (gr) {
                    std::cout << std::setw(8) << std::left << gr->gr_name << " ";
                } else {
                    std::cout << std::setw(8) << std::left << file_stat.st_gid << " ";
                }

                if (S_ISCHR(file_stat.st_mode) || S_ISBLK(file_stat.st_mode)) {
                     std::cout << std::setw(8) << ((file_stat.st_rdev >> 8) & 0xff) << "," << std::setw(3) << (file_stat.st_rdev & 0xff) << " ";
                } else {
                    std::cout << std::setw(8) << file_stat.st_size << " ";
                }

                std::cout << formatTime(file_stat.st_mtime) << " ";
                // Extract just the filename part if path was given
                size_t last_slash = target.find_last_of('/');
                std::string display_name = (last_slash != std::string::npos) ? target.substr(last_slash + 1) : target;
                std::cout << display_name << "\n";

            } else {
                // Simple format for single file
                 size_t last_slash = target.find_last_of('/');
                 std::string display_name = (last_slash != std::string::npos) ? target.substr(last_slash + 1) : target;
                 std::cout << display_name << "\n";
            }
        }
    }
}






// cd implementation
void builtin_cd( std::vector<std::string>& args, const std::string& shellHome) {
    if (args.size() > 2) {
        std::cout << "Invalid arguments\n";
        return;
    }

    std::string target;
    if (args.size() == 1) {
        // cd with no args → go to shell home (~)
        target = shellHome;
    } else {
        std::string path = args[1];

        if (path == "-") {
            if (prevDir.empty()) {
                std::cout << "cd: no previous directory\n";
                return;
            }
            target = prevDir;
        } else if (path == "." || path == "./") {
            return; // already here
        } else if (path == ".." || path == "../") {
             // Let chdir handle it// chdir will handle .. correctly
            target = "..";
        
        } else {
            target = expandTilde(path, shellHome);
        }
    }

    // Save current directory before changing
    char old_cwd[PATH_MAX];
    if (getcwd(old_cwd, sizeof(old_cwd)) == nullptr) {
        std::cerr << "cd: error getting current directory: " << strerror(errno) << "\n";
        return;
    }

    if (chdir(target.c_str()) == 0)
    {
        prevDir = old_cwd;
        if (args.size() == 2 && args[1] == "-")
        {
            char new_cwd[PATH_MAX];
            if (getcwd(new_cwd, sizeof(new_cwd)) != nullptr)
            {
                std::cout << new_cwd << std::endl;
            }
        }
    } 
    else
    {
        // Failure → print error
        std::cerr << "cd: " << target << ": " << strerror(errno) << "\n";
    }

}

// pwd implementation
std::string builtin_pwd() {
    char cwd[1024];
   // char *cwd=new char[1024];
    if (getcwd(cwd, sizeof(cwd))) {
        std::string str=cwd; 
        return str;
        
     //   std::cout << cwd << std::endl;
    } else {
        perror("pwd");
    }
}

// echo implementation
void builtin_echo( std::vector<std::string>& args) {
    for (size_t i = 1; i < args.size(); ++i) {
        std::cout << args[i];
        if (i < args.size() - 1) std::cout << " ";
    }
    std::cout << std::endl;
}




// Dispatcher
bool isBuiltinCommand( std::vector<std::string>& args) {
    if (args.empty()) return true;

    const std::string& cmd = args[0];

    if (cmd == "cd") {
        builtin_cd(args, shell_home);  // Use global shell_home
        return true;
    } else if (cmd == "pwd") {
         std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
        // failed redirection
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
           
        }
        std::cout<<builtin_pwd()<<"\n";

        dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
        return true;
    } else if (cmd == "echo") {

        std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
        // failed redirection
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
           
        }
        builtin_echo(args);

          dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
        return true;
    }else if(cmd=="ls")
    {
        std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
            // failed redirection
            dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
           
        }

    // --- run the builtin here ---
            builtin_ls(args, shell_home);

            // --- restore std fds ---
            dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);

       
        return true;
    }
    else if(cmd=="pinfo")
    {
         std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
        // failed redirection
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
           
        }
        builtin_pinfo(args, shell_home);

         dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
        return true;
    }
    else if(cmd=="search")
    {
                 std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
        // failed redirection
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
           
        }
        builtin_search(args);

                dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
        return true;
    }
    else if (cmd == "history") {
                 std::string input_file, output_file; bool append; 
        extractRedirections(args, input_file, output_file, append);
        int saved_stdin = dup(STDIN_FILENO);
        int saved_stdout = dup(STDOUT_FILENO);

        if (!setupRedirections(input_file, output_file, append)) {
        // failed redirection
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
           
        }
        
        if (args.size() == 2) {
            int num = std::stoi(args[1]);
            g_history.print(num);
        } else {
            g_history.print(10);  // default show 10
        }

         dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);
        return true;
    }

    return false;  // Not a built-in
}