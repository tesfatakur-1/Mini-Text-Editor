#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <vector>

class Trie {
public:
    static constexpr int ALPHABET_SIZE = 26;

    Trie();
    ~Trie();

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    void insert(const std::string& word);
    void insertText(const std::string& text);
    bool search(const std::string& word) const;
    std::vector<std::string> suggest(const std::string& prefix, int maxSuggestions = 15) const;

    void loadDefaultWords();
    void clear();

private:
    struct TrieNode {
        TrieNode* children[ALPHABET_SIZE];
        bool isEndOfWord;

        TrieNode();
    };

    TrieNode* root_;

    static std::string normalizeWord(const std::string& raw);
    void destroyNode(TrieNode* node);
    void collectWords(const TrieNode* node,
                      std::string& currentPrefix,
                      std::vector<std::string>& results,
                      int maxSuggestions) const;
};

#endif // TRIE_H
