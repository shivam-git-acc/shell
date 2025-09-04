#include<iostream>
#include"builtin.h"
#include"globals.h"
#include<cstring>
#include<unistd.h>
#include<sys/utsname.h>
#include<cstdlib>
#include<libgen.h>
#include<string>
#include<vector>
#include<algorithm>
#include"external.h"
#include <sys/wait.h> // For waitpid
#include"pipelines.h"
#include "Trie.h"
#include"History.h"
using namespace std;

string shell_home;  // Will store the directory from which shell was started
bool   g_interactive = false;
pid_t  g_shell_pgid  = 0;
pid_t  g_foreground_pid = -1; // track the current foreground child pid

Trie commandTrie;
Trie fileTrie;
bool csignal=false;

volatile sig_atomic_t got_sigint = 0;

void parseAndExecute(std::string& input) {
    // Copy input into modifiable buffer
    char* cstr = new char[input.length() + 1];
    strcpy(cstr, input.c_str());

    char* saveptr1;
    char* command = strtok_r(cstr, ";", &saveptr1);  // outer split on ';'

    while (command != nullptr) {
        // Trim leading spaces
        while (*command == ' ' || *command == '\t') command++;
        if (strlen(command) == 0) {
            command = strtok_r(nullptr, ";", &saveptr1);
            continue;
        }

        // Trim trailing spaces
        char* end = command + strlen(command) - 1;
        while (end > command && (*end == ' ' || *end == '\t'))
            *end-- = '\0';

        // Background check
        bool isBackground = false;
        int len = strlen(command);
        if (len > 0 && command[len-1] == '&') {
            isBackground = true;
            command[len-1] = '\0';
            while (len > 0 && (command[len-1] == ' ' || command[len-1] == '\t')) {
                command[--len] = '\0';
            }
        }

        // Tokenize command into args
        std::vector<std::string> args;
        char* saveptr2;
        char* token = strtok_r(command, " \t\n", &saveptr2);
        while (token != nullptr) {
            args.push_back(token);
            token = strtok_r(nullptr, " \t\n", &saveptr2);
        }

        // Execute
          // ---------------------------
        // NEW: Detect and run pipeline
        // ---------------------------
        if (!args.empty()) {
        std::vector<std::string> args_clean;
        args_clean=preprocessArgs(args);

        args.swap(args_clean);

       
            bool hasPipe = false;
            for (auto& t : args) {
                if (t == "|") {
                    hasPipe = true;
                    break;
                }
            }
               // cout<<hasPipe;
            

            if (hasPipe) {
                Pipeline pipeline;
                pipeline.isBackground = isBackground;
                if (parsePipeline(args, pipeline)) {
                    executePipeline(pipeline);
                }
            }
            else
            {
                // No pipeline: handle normally
                if (!args.empty())
                {
                    if(!isBuiltinCommand(args))
                    {
                        external_command(args, isBackground);
                        std::cout << "(External command: " << args[0] << (isBackground ? " &)" : ")") << std::endl;
                    }
                }
            }
        }


        // if (!args.empty()) {
        //     if (!isBuiltinCommand(args)) {
        //         external_command(args, isBackground);
        //         std::cout << "(External command: " << args[0]
        //                   << (isBackground ? " &)" : ")") << std::endl;
        //     }
        // }

        // Next ';' command
        command = strtok_r(nullptr, ";", &saveptr1);
    }

    delete[] cstr;
}



/*
  Sets the shell_home string to the current working directory.
 
  The shell_home string is used by get_current_dir() to print the current
  directory relative to the user's home directory.
 
  If getcwd() fails, the shell_home string is set to "." as a fallback.
 */



void Initialize_Shell_Home() {

    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd))!=nullptr)
    {
        shell_home = string(cwd);
      
    } 
    else {
      
        perror("getcwd");
        shell_home=".";  // fallback
    }
}
string get_current_dir()
{

    char cwd[1024];
    if (getcwd(cwd,sizeof(cwd))==nullptr) {
        return "?";  // failed to get cwd
    }

    string current_dir(cwd);

    // Check if current_dir starts with shell_home
    if (current_dir.find(shell_home)==0)
    {  // prefix match
        if (current_dir==shell_home) {
            return "~";  // exact match → show ~
        } else {
            return "~" + current_dir.substr(shell_home.length());  // extract inside path till npos by removing shell_home prefix
        }
    }

    return current_dir;  // not under shell home,show full path


    
}
Trie *callfileback()
{
    return &fileTrie;
}
Trie *callcommandback()
{
    return &commandTrie;
}
string display_prompt()
{
    char * username;
    char system_name[100];
    string current_directory;
    username=getenv("USER");
    current_directory=get_current_dir();
    gethostname(system_name,100);
//    cout<<username<<"@"<<system_name<<":"<<current_directory<<"$ ";
    return string(username) + "@" + system_name + ":" + current_directory + "$ ";
    
}

string trim(const string& str) {
    size_t first=str.find_first_not_of(" \t\r\n");//finding prefix whitespaces
    if (first==string::npos)
    {
        return ""; // its an all whitespace string ,if the string is nothing but spaces, tabs, or newlines, treat it as empty
    }
    size_t last = str.find_last_not_of(" \t\r\n");//finding suffix whitespaces

    return str.substr(first, last - first + 1);//triming both of them and returning meaningful string
}
int main()
{
    g_interactive = isatty(STDIN_FILENO);
    if (g_interactive) {
        // Put shell in its own process group and take terminal control.
        g_shell_pgid = getpid();
        if (setpgid(0, 0) < 0 && errno != EACCES) {
            perror("setpgid(shell)");
        }
        if (tcsetpgrp(STDIN_FILENO, g_shell_pgid) < 0) {
            perror("tcsetpgrp(shell)");
        }
        install_shell_signal_policy();
    }
    Initialize_Shell_Home();

        // Init commandTrie (builtins + PATH executables)
    populateCommandTrie(commandTrie);

    string input="";

    while(true)
    {
            reap_background();
        
        string prompt=display_prompt();
        
    /*   if(!getline(cin,input))
        {
            handle_exit();
           // break; 
        }*/
       input =readwithAutocomplete(prompt,commandTrie,fileTrie,false);
        //input = readwithAutocomplete(prompt);
     
        input=trim(input);

        if(input.empty())
        {
            continue;
        }

        g_history.add(input);
      
        
        // Process command...
        parseAndExecute(input);

    }
    
    return 0;
}