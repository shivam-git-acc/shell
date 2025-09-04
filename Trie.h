// Trie.h
#ifndef TRIE_H
#define TRIE_H

#include <vector>
#include <string>

class Trie {
private:
    static const int NUM_CHARS = 65;  // a-z (26), A-Z (26), 0-9 (10), _, -, .
    Trie* children[NUM_CHARS];
    bool isleaf;

    // Helper: Map char to index
    int charToIndex(char c);

    // Helper: Map index to char
    char indexToChar(int idx);

    // DP calculation for autocorrect
    void calculate_dp(std::vector<char>& v, std::vector<std::vector<int>>& v_dp,char* input, int len);

    // Autocorrect: find words within edit distance 3
    void Autocorrect(Trie* nodeptr, std::vector<char>& v,std::vector<std::vector<char>>& v_str,std::vector<std::vector<int>>& v_dp, char* input, int len);

    // Backtracking: collect all suffixes from current node
    void Backtracking(Trie* nodeptr, std::vector<char>& v,std::vector<std::vector<char>>& v_str);

public:
    // Constructor
    Trie();

    // Insert a string into the trie
    void insert(const char* str, int i, int len);

    // Check if a string exists
    int spellcheck(const char* str, int i, int len);

    // Autocomplete: find all strings with given prefix
    void Autocomplete(char* str, int len, std::vector<char>& v,std::vector<std::vector<char>>& v_str);
};

// Custom strlen that stops at space or null
int strlen_custom(const char* str);
void populateCommandTrie(Trie &commandTrie);
std::string readwithAutocomplete(std::string &prompt,Trie &,Trie &,bool emerg);
void refreshFileTrie(Trie &);

#endif // TRIE_H