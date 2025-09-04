#ifndef GLOBALS_H
#define GLOBALS_H

#include <string>
#include"Trie.h"
#include <csignal>   // for sig_atomic_t, sigaction

extern volatile sig_atomic_t got_sigint ;
extern std::string shell_home;  // declaration (not definition)
extern std::string prevDir;
// --- Global variable to track foreground process PID ---
// -1 means no foreground process is running
extern bool g_interactive;
extern pid_t g_shell_pgid;
extern pid_t g_foreground_pid;
extern bool csignal;
Trie * callfileback();
Trie *callcommandback();
std::string display_prompt();
#endif
