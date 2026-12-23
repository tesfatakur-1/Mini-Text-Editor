#include <cctype>
#include "Trie.h"
using namespace std;

TrieNode* Trie::newNode() {
    TrieNode* node = new TrieNode;
    node->isEnd = false;
    for (int i = 0; i < 26; i++) {
        node->children[i] = NULL;
    }
    return node;
}

Trie::Trie() {
    root = newNode();
    found = 0;
}

Trie::~Trie() {
    freeNode(root);
}

// delete a node and everything below it
void Trie::freeNode(TrieNode* node) {
    if (node == NULL) {
        return;
    }
    for (int i = 0; i < 26; i++) {
        freeNode(node->children[i]);
    }
    delete node;
}

void Trie::clear() {
    freeNode(root);
    root = newNode();
}

// Add a word: follow its letters from the root, creating the missing nodes
void Trie::insert(string word) {
    // only words made of letters a-z are allowed
    for (size_t i = 0; i < word.length(); i++) {
        char ch = tolower((unsigned char)word[i]);
        if (ch < 'a' || ch > 'z') {
            return;
        }
    }

    TrieNode* current = root;
    for (size_t i = 0; i < word.length(); i++) {
        int index = tolower((unsigned char)word[i]) - 'a';     // a=0, b=1, ... z=25
        if (current->children[index] == NULL) {
            current->children[index] = newNode();
        }
        current = current->children[index];
    }
    current->isEnd = true;                                      // a word ends here
}

// Collect every word below this node (A to Z, because we visit a, b, c ... in order)
void Trie::collect(TrieNode* node, string word, string results[], int maxResults) {
    if (node == NULL || found >= maxResults) {
        return;
    }
    if (node->isEnd) {
        results[found] = word;
        found++;
    }
    for (int i = 0; i < 26; i++) {
        if (node->children[i] != NULL) {             // only follow letters that really exist
            collect(node->children[i], word + (char)('a' + i), results, maxResults);
        }
    }
}

// Find the words that start with 'prefix'
int Trie::suggest(string prefix, string results[], int maxResults) {
    TrieNode* current = root;
    string word = "";

    // 1) walk down the path of the prefix
    for (size_t i = 0; i < prefix.length(); i++) {
        char ch = tolower((unsigned char)prefix[i]);
        if (ch < 'a' || ch > 'z') {
            return 0;                                           // not a letter
        }
        int index = ch - 'a';
        if (current->children[index] == NULL) {
            return 0;                                           // no word starts like this
        }
        current = current->children[index];
        word = word + ch;
    }

    // 2) collect all words below that point
    found = 0;
    collect(current, word, results, maxResults);
    return found;
}