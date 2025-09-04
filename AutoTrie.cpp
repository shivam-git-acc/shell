#include"Trie.h"
#include <iostream>
#include <vector>
using namespace std;

   Trie:: Trie() {
        for (int i = 0; i < 65; i++) children[i] = NULL;
        isleaf = false;
    }

        // Insertion
    void Trie:: insert(const char* str, int i, int len) {
        if (i >= len) {
            isleaf = true;
            return;
        }
        int index = charToIndex(str[i]);
        if (index == -1) return;

        if (children[index] == NULL) children[index] = new Trie();
        children[index]->insert(str, i + 1, len);
    }

    // Spell check
    int Trie:: spellcheck(const char* str, int i, int len) {
        if (i >= len && isleaf) return 1;

        int index = charToIndex(str[i]);
        if (index == -1 || children[index] == NULL) return 0;

        return children[index]->spellcheck(str, i + 1, len);
    }

    void Trie:: Autocorrect(Trie* nodeptr, vector<char>& v, vector<vector<char>>& v_str,
                     vector<vector<int>>& v_dp, char* input, int len) {
        if (nodeptr->isleaf) {
            vector<int> latest_dp = v_dp.back();
            if (latest_dp[len] <= 3) {
                v_str.push_back(v);
            }
        }

        for (int i = 0; i < 65; i++) {
            if (nodeptr->children[i] != NULL) {
                char c = indexToChar(i);
                v.push_back(c);
                calculate_dp(v, v_dp, input, len);
                Autocorrect(nodeptr->children[i], v, v_str, v_dp, input, len);
                v.pop_back();
                v_dp.pop_back();
            }
        }
    }


    // Map character to index
    int Trie:: charToIndex(char c) {
        if (c >= 'a' && c <= 'z') return c - 'a';
        if (c >= 'A' && c <= 'Z') return 26 + (c - 'A');
        if (c >= '0' && c <= '9') return 52 + (c - '0');
        if (c == '_') return 62;
        if (c == '-') return 63;
        if (c == '.') return 64;
        return -1; // unsupported character
    }

    // Map index back to character
    char Trie:: indexToChar(int idx) {
        if (idx < 26) return 'a' + idx;
        if (idx < 52) return 'A' + (idx - 26);
        if (idx < 62) return '0' + (idx - 52);
        if (idx == 62) return '_';
        if (idx == 63) return '-';
        return '.';
    }

    // DP calculation for autocorrect
    void Trie:: calculate_dp(vector<char>& v, vector<vector<int>>& v_dp, char* input, int len) {
        int j = v.size();
        vector<int> dp(len + 1);
        dp[0] = j;

        v_dp.push_back(dp);

        for (int i = 1; i <= len; i++) {
            if (input[i - 1] == v[j - 1]) {
                v_dp[j][i] = v_dp[j - 1][i - 1];
            } else {
                v_dp[j][i]=min((1+v_dp[j-1][i]),(1+v_dp[j][i-1]));
                v_dp[j][i]=min(v_dp[j][i],1+v_dp[j-1][i-1]);
               // v_dp[j][i] = min({1 + v_dp[j - 1][i], 1 + v_dp[j][i - 1], 1 + v_dp[j - 1][i - 1]});
            }
        }
    }

        // Autocomplete for prefix
    void Trie:: Autocomplete(char* str, int len, vector<char>& v, vector<vector<char>>& v_str) {
        Trie* nodeptr = this;

        for (int i = 0; i < len; i++) {
            int index = charToIndex(str[i]);
            if (index == -1 || nodeptr->children[index] == NULL) {
              //  cout << "error: no such string" << endl;
                return;
            }
            v.push_back(str[i]);
            nodeptr = nodeptr->children[index];
        }

        Backtracking(nodeptr, v, v_str);
    }

    // Autocorrect within edit distance 3


    // Backtracking for autocomplete
    void Trie:: Backtracking(Trie* nodeptr, vector<char>& v, vector<vector<char>>& v_str) {
        if (nodeptr->isleaf) v_str.push_back(v);

        for (int i = 0; i < 65; i++) {
            if (nodeptr->children[i] != NULL) {
                char c = indexToChar(i);
                v.push_back(c);
                Backtracking(nodeptr->children[i], v, v_str);
                v.pop_back();
            }
        }
    }



// Helper to calculate string length
int strlen_custom(const char* str) {
    int len = 0;
    while (str[len] != '\0' && str[len] != ' ') len++;
    return len;
}