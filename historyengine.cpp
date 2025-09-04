#include "History.h"
#include <fstream>
#include <iostream>
#include <cstdlib> // for getenv

History g_history; // global instance
History::History() {
    // Store in HOME dir
    const char *home = getenv("HOME");
    if (home) {
        historyFile = std::string(home) + "/.my_shell_history";
    } else {
        historyFile = ".my_shell_history";
    }
    load();
}

void History::load() {
    buffer.clear();
    std::ifstream fin(historyFile);
    std::string line;
    while (std::getline(fin, line)) {
        if (!line.empty()) buffer.push_back(line);
        if (buffer.size() > MAX_HISTORY) buffer.pop_front();
    }
}

void History::save() {
    std::ofstream fout(historyFile, std::ios::trunc);
    for (auto &cmd : buffer) {
        fout << cmd << "\n";
    }
}

void History::add(const std::string &cmd) {
    if (cmd.empty()) return;
    buffer.push_back(cmd);
    if (buffer.size() > MAX_HISTORY) {
        buffer.pop_front();
    }
}

void History::print(int num) {
    if (num > (int)buffer.size()) num = buffer.size();
    for (int i = buffer.size() - num; i < (int)buffer.size(); i++) {
        std::cout << buffer[i] << "\n";
    }
}

std::string History::get(int index) {
    if (index >= 0 && index < (int)buffer.size())
        return buffer[index];
    return "";
}

int History::size() const {
    return buffer.size();
}
