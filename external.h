#ifndef EXTERNAL_H
#define EXTERNAL_H

#include <vector>
#include <string>

void external_command(std::vector<std::string>& args, bool background);
void install_shell_signal_policy();
void reap_background();
void handle_exit();
bool setupRedirections(const std::string& input_file,const std::string& output_file,bool append);
void extractRedirections(std::vector<std::string>& args, std::string& input_file, std::string& output_file, bool& append);
std::vector<std::string> preprocessArgs(std::vector<std::string>& args);
#endif // EXTERNAL_H
