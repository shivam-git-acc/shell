#ifndef HISTORY_H
#define HISTORY_H

#include <deque>
#include <string>

class History {
private:
    std::deque<std::string> buffer;
    const size_t MAX_HISTORY = 20;
    std::string historyFile;

public:
    History();

    void load();                     // Load from file
    void save();                     // Save to file
    void add(const std::string &cmd); // Add new command
    void print(int num = 10);        // Print last <num> commands
    std::string get(int index);      // Random access
    int size() const;                // Number of commands
};
extern History g_history;
#endif
