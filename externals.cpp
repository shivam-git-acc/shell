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
#include"Trie.h"
#include <csignal>   // for sig_atomic_t, sigaction


using namespace std;



// --- Global to track the PID of the currently running foreground process ---
// --- Global to track the PID of the currently running foreground process ---



vector<pid_t> background_jobs;  // track all background jobs
// Forward declaration
//void reap_background();
void sigint_handler(int) {
    got_sigint = 1;   // mark that SIGINT happened
    cout<<"fd";
}
void handle_exit() {
    cout << "\nExiting shell... Killing background jobs...\n";

    for (pid_t pid : background_jobs) {
        if (kill(pid, 0) == 0) {          // check if process is alive
            kill(pid, SIGTERM);           // try graceful terminate
            sleep(1);                     // give it time
            kill(pid, SIGKILL);           // force kill if still alive
            cerr << "[Killed background job PID " << pid << "]\n";
        }
    }

    exit(0);
}

void install_shell_signal_policy() {
    // ---- Handle SIGINT with our handler ----
    struct sigaction sa_int{};
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;   // <---- Don't use SA_RESTART for Ctrl+C!
    sa_int.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa_int, nullptr);

    // ---- Ignore other job-control signals ----
    struct sigaction sa_ignore{};
    sigemptyset(&sa_ignore.sa_mask);
    sa_ignore.sa_flags = 0;
    sa_ignore.sa_handler = SIG_IGN;
    sigaction(SIGTSTP, &sa_ignore, nullptr);
    sigaction(SIGQUIT, &sa_ignore, nullptr);
    sigaction(SIGTTIN, &sa_ignore, nullptr);
    sigaction(SIGTTOU, &sa_ignore, nullptr);

    // Ignore SIGHUP so background jobs survive
    signal(SIGHUP, SIG_IGN);

    // ---- Reap background children ----
    struct sigaction chld_sa{};
    sigemptyset(&chld_sa.sa_mask);
    chld_sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    chld_sa.sa_handler = [](int){ reap_background(); };
    sigaction(SIGCHLD, &chld_sa, nullptr);
}


// Install shell-level signal policy: ignore terminal-generated signals in shell
/*void install_shell_signal_policy() {
    struct sigaction sa{};
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    // Shell should NOT die or stop from terminal signals.

     sa.sa_handler = sigint_handler;
        

        // Otherwise: shell will just redisplay prompt in read loop
   
    
   sa.sa_handler = [](int){
        //string str="\n";
        Trie *commanddummy=callcommandback();
        Trie *filedummy=callfileback();
        refreshFileTrie(*filedummy);
        string str=display_prompt();
        csignal=true;
        const char msg[] = "^C\n";
        
        
        write(STDOUT_FILENO, msg, sizeof(msg)-1);
         
        readwithAutocomplete(str,*commanddummy,*filedummy,true);
        

        // Otherwise: shell will just redisplay prompt in read loop
    };
     sigaction(SIGINT,  &sa, nullptr);   
    sa.sa_handler = SIG_IGN;
    sigaction(SIGTSTP, &sa, nullptr);   // ignore Ctrl+Z in shell
    sigaction(SIGQUIT, &sa, nullptr);
    sigaction(SIGTTIN, &sa, nullptr);
    sigaction(SIGTTOU, &sa, nullptr);

    // Ignore SIGHUP in shell so background jobs aren't killed because the shell handled a HUP.
    signal(SIGHUP, SIG_IGN);

    // Install SIGCHLD handler to reap finished background children
    struct sigaction chld_sa{};
    chld_sa.sa_handler = [](int){ reap_background(); };
    sigemptyset(&chld_sa.sa_mask);
    chld_sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &chld_sa, nullptr);
}
*/
// Restore default signals in child before exec
void restore_default_signals_in_child() {
    struct sigaction da{};
    sigemptyset(&da.sa_mask);
    da.sa_flags = 0;
    da.sa_handler = SIG_DFL;
    sigaction(SIGINT,  &da, nullptr);
    sigaction(SIGTSTP, &da, nullptr);
    sigaction(SIGQUIT, &da, nullptr);
    sigaction(SIGTTIN, &da, nullptr);
    sigaction(SIGTTOU, &da, nullptr);
    // Make sure child receives SIGHUP by default (important for programs like vim)
    sigaction(SIGHUP, &da, nullptr);
}

// Reap any finished background children (non-blocking)
void reap_background() {
    int status;
    pid_t wpid;
    // Use WNOHANG to not block; loop to reap all dead children
    while ((wpid = waitpid(-1, &status, WNOHANG)) > 0) {
        if (WIFEXITED(status)) {
            std::cout << "[bg] PID " << wpid << " exited (" << WEXITSTATUS(status) << ")\n";
        } else if (WIFSIGNALED(status)) {
            std::cout << "[bg] PID " << wpid << " killed by signal " << WTERMSIG(status) << "\n";
        } else if (WIFSTOPPED(status)) {
            std::cout << "[bg] PID " << wpid << " stopped by signal " << WSTOPSIG(status) << "\n";
        }

        std::cout.flush();
        // erase finished background job
        background_jobs.erase(
            std::remove(background_jobs.begin(), background_jobs.end(), wpid),
            background_jobs.end()
        );
    }
}

// Execute external command (foreground/background)
void external_command( std::vector<std::string> &args, bool background) {
    if (args.empty()) return;

    

    std::string input_file, output_file;
    bool append;

    // Extract redirections before fork
    extractRedirections(args, input_file, output_file, append);

    
    if (args.empty()) return;

    // Build argv for execvp
    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (auto &s : args) argv.push_back(const_cast<char*>(s.c_str()));
    argv.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        // --- Child ---
        // Put child in its own process group so shell and job are separated.
        setpgid(0, 0);

        // If interactive and foreground, give child the terminal BEFORE exec
        if (g_interactive && !background) {
            tcsetpgrp(STDIN_FILENO, getpid()); // best-effort; ignore errors
        }

        // Child should obey default signal behavior (die on Ctrl+C, stop on Ctrl+Z, receive SIGHUP).
        restore_default_signals_in_child();

        // Setup file redirections
        if (!setupRedirections(input_file, output_file, append))
        {
            exit(1);
        }

        // Exec the command
        execvp(argv[0], argv.data());
        // If exec fails
        perror("execvp");
        _exit(127);
    } else {
        // --- Parent (Shell) ---
        // Ensure child has its own process group.
        if (setpgid(pid, pid) < 0 && errno != EACCES) {
            // ignore EACCES which may happen in some race conditions
            perror("setpgid");
        }

        if (background) {
            // Background job: shell stays in control of terminal
            background_jobs.push_back(pid);
            std::cout << "[bg] started PID " << pid << ": " << args[0] << "\n";
            std::cout.flush();
        } else {
            // Foreground job: give terminal to child process group and wait
            g_foreground_pid = pid;

            if (g_interactive) {
                // give terminal to the child's process group
                if (tcsetpgrp(STDIN_FILENO, pid) < 0) {
                    // if it fails, continue anyway; wait/wakeup will handle.
                }
            }

            int status;
            // Wait until the child exits or is stopped.
            while (true) {
                pid_t w = waitpid(pid, &status, WUNTRACED);
                if (w == -1) {
                    if (errno == EINTR) continue;
                    perror("waitpid");
                    break;
                }
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    // finished normally or killed
                    break;
                }
                if (WIFSTOPPED(status)) {
                    std::cout << "[fg] PID " << pid << " stopped\n";
                    std::cout.flush();
                    // child is stopped; keep as background/stopped job (you can implement jobs list)
                    break;
                }
            }

            // Restore terminal control to shell
            if (g_interactive) {
                if (tcsetpgrp(STDIN_FILENO, g_shell_pgid) < 0) {
                    // possible error if shell lost terminal; ignore for now
                }
            }
            g_foreground_pid = -1;
        }
    }
}