#ifndef BUILTIN_H
#define BUILTIN_H

#include <vector>
#include <string>

// Returns true if the command is a built-in, and executes it
bool isBuiltinCommand( std::vector<std::string>& args);
void builtin_cd( std::vector<std::string>& args, const std::string& shellHome);
std::string builtin_pwd();
void builtin_echo( std::vector<std::string>& args);
void builtin_pinfo( std::vector<std::string>& args, const std::string& shellHome);
// --- New for ls ---
void builtin_ls(std::vector<std::string>& args, const std::string& shellHome);
void builtin_search( std::vector<std::string>& args);

#endif