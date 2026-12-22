#ifndef TRIE_H
#define TRIE_H

#include <string>
using namespace std;

// One node of the trie = one letter on the path of a word
struct TrieNode {
    TrieNode* children[26];   // one place for each letter a-z (NULL if no word uses it)
    bool isEnd;               // true if a word ends at this node
};

class Trie {
private:
    TrieNode* root;
    int found;                // how many suggestions we have collected so far

    TrieNode* newNode();
    void freeNode(TrieNode* node);
    void collect(TrieNode* node, string word, string results[], int maxResults);

public:
    Trie();
    ~Trie();

    void insert(string word);                                      // add a word (letters only)
    int suggest(string prefix, string results[], int maxResults);  // words that start with prefix, A to Z
    void clear();                                                  // remove all words
};

#endif