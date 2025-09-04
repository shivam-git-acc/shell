#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/utsname.h>
#include <cstdlib>
#include <libgen.h>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/wait.h>
#include <dirent.h>
#include <termios.h>
#include <sys/stat.h>
#include"History.h"
#include "builtin.h"
#include "globals.h"
#include "external.h"
#include "pipelines.h"
#include "Trie.h"   // Trie with support for a-z, A-Z, 0-9, ., -, _

using namespace std;




// -----------------------
// Global Tries
// -----------------------


// -----------------------
// Helper: refresh fileTrie (called only on TAB)
// -----------------------
void refreshFileTrie(Trie &fileTrie) {
    fileTrie = Trie(); // reset

    DIR* dir = opendir(".");
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            string fname(entry->d_name);
            fileTrie.insert(fname.c_str(), 0, fname.size());
        }
        closedir(dir);
    }
}

// -----------------------
// Helper: populate commandTrie with PATH executables + builtins
// -----------------------
void populateCommandTrie(Trie &commandTrie) {
    commandTrie = Trie();

    // Builtins
    vector<string> builtins = {"cd", "pwd", "echo", "ls", "exit"};
    for (auto& cmd : builtins) {
        commandTrie.insert(cmd.c_str(), 0, cmd.size());
    }

    // Get PATH environment variable
   // const char *path_env=builtin_pwd().c_str();
       char* path_env = getenv("PATH");
    if (!path_env) return;
  

    string path(path_env);
    size_t start = 0;
    while (start < path.size()) {
        size_t end = path.find(':', start);
        if (end == string::npos) end = path.size();

        string dirpath = path.substr(start, end - start);
        DIR* dir = opendir(dirpath.c_str());
        if (dir) {
            struct dirent* entry;
            while ((entry = readdir(dir)) != nullptr) {
                string fname(entry->d_name);

                string fullpath = dirpath + "/" + fname;
                struct stat sb;
                if (stat(fullpath.c_str(), &sb) == 0 && (sb.st_mode & S_IXUSR)) {
                    commandTrie.insert(fname.c_str(), 0, fname.size());
                }
            }
            closedir(dir);
        }
        start = end + 1;
    }
}
/*
string readInputWithAutocompletes() {
    string buffer;
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    char c;
    while (true) {
        if (read(STDIN_FILENO, &c, 1) <= 0) break;

        if (c == '\n') { // Enter
            cout << endl;
            break;
        } 
        else if (c == 127 || c == '\b') { // Backspace
            if (!buffer.empty()) {
                buffer.pop_back();
                cout << "\b \b" << flush;
            }
        } 
        else if (c == 9) { // TAB key
            // Get last token
            size_t pos = buffer.find_last_of(" ");
            string prefix;
            if (pos == string::npos) {
                prefix = buffer; // first word (command)
            } else {
                prefix = buffer.substr(pos + 1);
            }

            vector<char> v;
            vector<vector<char>> v_str;

            bool firstWord = (pos == string::npos);
            Trie &trie = firstWord ? commandTrie : fileTrie;

            if (!firstWord) {
                // Rebuild fileTrie dynamically
                refreshFileTrie(fileTrie);
            }

            trie.Autocomplete((char*)prefix.c_str(), prefix.size(), v, v_str);

            if (v_str.size() == 1) {
                // Replace last token with completion
                string completion;
                for (auto ch : v_str[0]) completion.push_back(ch);

                if (pos == string::npos) {
                    buffer = completion;
                } else {
                    buffer = buffer.substr(0, pos + 1) + completion;
                }

                cout << "\r" << buffer << flush;
            } 
            else if (v_str.size() > 1) {
                cout << "\n";
                for (auto& word : v_str) {
                    for (auto& ch : word) cout << ch;
                    cout << "  ";
                }
                cout << "\n" << buffer << flush;
            }
        } 
        else {
            buffer.push_back(c);
            cout << c << flush;
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return buffer;
}
*/


// Example autocomplete function

// -----------------------
// Helper: render the input line and restore cursor
// -----------------------
void render(const std::string &prompt, const std::string &input, size_t cursorPos) {
        std::cout << "\r" << prompt << input << "\033[K" << std::flush;
 //   std::cout << "\r" << prompt << input << " " << std::flush; // clear old tail
    size_t target = prompt.size() + cursorPos;
    size_t current = prompt.size() + input.size();

    while (current > target) {
        std::cout << "\b";
        current--;
    }
    std::cout.flush();
}

// -----------------------
// Main input function with autocomplete support
// -----------------------
std::string readwithAutocomplete( std::string &prompt,Trie &commandTrie,Trie &fileTrie,bool emerg) { 
 //   cout<<"dffrg";
 struct termios orig_termios, raw;
    tcgetattr(STDIN_FILENO, &orig_termios);
    raw = orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);

    std::string input;
    size_t cursorPos = 0;
    char c;

    static int historyIndex = -1;
    std::cout << prompt << std::flush;

    while (true) {
    
        //if (read(STDIN_FILENO, &c, 1) == -1) continue;
        if (read(STDIN_FILENO, &c, 1) == -1) {
            if (errno == EINTR && got_sigint) {
                const char msg[] = "^C\n";
                write(STDOUT_FILENO, msg, sizeof(msg)-1);

                std::string prompt = display_prompt();
                render(prompt, "", 0);

                got_sigint = 0;   // reset here
                continue;
            }
            continue; // other error
        }


          if (got_sigint) {
            cout << "^C\n";
            got_sigint = 0;
            continue;   // redisplay prompt cleanly
        }

     

        if (c == '\n') { // ENTER
         
           std::cout <<std::endl;
          csignal=false;
          historyIndex=-1;
            break;
        }


        else if (c == 4) { // Ctrl+D
            std::cout << "^D\n";
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
            g_history.save();
            handle_exit();   // your exit handler
            return "";
        }
        else if (c == 127) { // BACKSPACE
            if (cursorPos > 0) {
                input.erase(cursorPos - 1, 1);
                cursorPos--;
                render(prompt, input, cursorPos);
            }
        }
        else if (c == '\x1b') { // ESC sequence (arrows)
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 0) continue;
            if (read(STDIN_FILENO, &seq[1], 1) == 0) continue;

            if (seq[0] == '[') {
                if (seq[1] == 'D' && cursorPos > 0) { // LEFT
                    cursorPos--;
                    render(prompt, input, cursorPos);
                }
                else if (seq[1] == 'C' && cursorPos < input.size()) { // RIGHT
                    cursorPos++;
                    render(prompt, input, cursorPos);
                }

                else if (seq[1] == 'A') { // Up arrow → previous history
            cout<<"up" ;
                if (g_history.size() > 0) {
                    if (historyIndex == -1) historyIndex = g_history.size();
                    if (historyIndex > 0) historyIndex--;
                    input = g_history.get(historyIndex);   // here was buffer
                    cursorPos = input.size();
                    render(prompt, input, cursorPos);
                }
            }
            else if (seq[1] == 'B') { // Down arrow → next history
                
                if (historyIndex != -1) {
                    if (historyIndex < g_history.size() - 1) {
                        historyIndex++;
                        input = g_history.get(historyIndex);  // here was buffer
                    } else {
                        historyIndex = -1;
                        input.clear();
                    }
                    cursorPos = input.size();
                    render(prompt, input, cursorPos);
                }
        }

        }
    }

    //            if (iscntrl(c) && c != '\n' && c != '\t' && c != 127) {
    //     continue; // skip
    // }
        else if (c == '\t') { // TAB → Autocomplete
    // 1. Extract current token
    size_t pos = input.find_last_of(" ");
    std::string token = (pos == std::string::npos) ? input : input.substr(pos + 1);

    // Trim leading spaces
    size_t firstNonSpace = token.find_first_not_of(' ');
    if (firstNonSpace != std::string::npos)
        token = token.substr(firstNonSpace);
    else
        token.clear();

    std::string origToken = token;   // what user typed
    std::string lookupToken = token; // for trie search

    // 2. Strip spaces and ./, ~/
    lookupToken.erase(std::remove(lookupToken.begin(), lookupToken.end(), ' '), lookupToken.end());

    if (lookupToken.rfind("./", 0) == 0) {
        lookupToken.erase(0, 2);
    }
    else if (lookupToken.rfind("~/", 0) == 0) {
        lookupToken.erase(0, 2);
    }
    else if (lookupToken.rfind("/", 0) == 0) {
        lookupToken.erase(0, 1);
    }

    // 3. Decide which trie to use
    Trie* triePtr = nullptr;
    Trie tempTrie;
    std::string lookupBase, prefixBase;

    bool isFirstWord = (pos == std::string::npos);

    bool forcedFileTrie = 
        (origToken.rfind("./", 0) == 0) ||
        (origToken.rfind("/", 0) == 0)  ||
        (origToken.rfind("~/", 0) == 0);

    if (isFirstWord && !forcedFileTrie) {
        // First token → commandTrie
        triePtr = &commandTrie;
        lookupBase = lookupToken;
        prefixBase = "";
    } else {
        // File completion
        refreshFileTrie(fileTrie);
        triePtr = &fileTrie;

        // If token has a path component
        size_t slashPos = lookupToken.find_last_of('/');
        if (slashPos != std::string::npos) {
            std::string dirpath = lookupToken.substr(0, slashPos);
            lookupBase = lookupToken.substr(slashPos + 1);

            // preserve prefix
            size_t origSlash = origToken.find_last_of('/');
            std::string origBase = (origSlash == std::string::npos) ? origToken : origToken.substr(origSlash + 1);
            prefixBase = origToken.substr(0, origToken.size() - origBase.size());

            // Build temp trie for that dir
            DIR* dir = opendir(dirpath.empty() ? "." : dirpath.c_str());
            if (dir) {
                struct dirent* entry;
                while ((entry = readdir(dir)) != nullptr) {
                    tempTrie.insert(entry->d_name, 0, strlen(entry->d_name));
                }
                closedir(dir);
            }
            triePtr = &tempTrie;
        } else {
            lookupBase = lookupToken;
            prefixBase = origToken.substr(0, origToken.size() - lookupBase.size());
        }
    }

    // 4. Query trie
    std::vector<char> v;
    std::vector<std::vector<char>> v_str;
    triePtr->Autocomplete((char*)lookupBase.c_str(), (int)lookupBase.size(), v, v_str);

    // 5. Handle results
    if (v_str.size() == 1) {
        std::string completion(v_str[0].begin(), v_str[0].end());
        std::string result = prefixBase + completion;

        // Check if it's a directory → append '/'
        struct stat sb;
        if (stat(result.c_str(), &sb) == 0 && S_ISDIR(sb.st_mode)) {
            result += "/";
        }

        if (isFirstWord && !forcedFileTrie) {
            input = result;
        } else {
            input = input.substr(0, pos + 1) + result;
        }
        cursorPos = input.size();
        render(prompt, input, cursorPos);
    }
    else if (v_str.size() > 1) {
        std::cout << "\n";
        for (auto& word : v_str) {
            std::cout << prefixBase;
            for (char ch : word) std::cout << ch;
            std::cout << "  ";
        }
        std::cout << "\n";
        render(prompt, input, cursorPos);
    }
    else {
        std::cout << "\a" << std::flush; // beep only
    }

        }
        else { // Normal char insert
            input.insert(cursorPos, 1, c);
            cursorPos++;
            render(prompt, input, cursorPos);
        }
    }

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    return input;
}