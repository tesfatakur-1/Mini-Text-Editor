#include "Trie.h"

#include <cctype>

Trie::TrieNode::TrieNode() : isEndOfWord(false) {
    for (int i = 0; i < ALPHABET_SIZE; ++i) {
        children[i] = nullptr;
    }
}

Trie::Trie() : root_(new TrieNode()) {}

Trie::~Trie() {
    destroyNode(root_);
    root_ = nullptr;
}

void Trie::destroyNode(TrieNode* node) {
    if (node == nullptr) {
        return;
    }
    for (int i = 0; i < ALPHABET_SIZE; ++i) {
        if (node->children[i] != nullptr) {
            destroyNode(node->children[i]);
        }
    }
    delete node;
}

std::string Trie::normalizeWord(const std::string& raw) {
    std::string cleaned;
    cleaned.reserve(raw.size());
    for (unsigned char ch : raw) {
        if (std::isalpha(ch)) {
            cleaned.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return cleaned;
}

void Trie::insert(const std::string& word) {
    std::string clean = normalizeWord(word);
    if (clean.empty()) {
        return;
    }

    TrieNode* current = root_;
    for (char ch : clean) {
        int index = ch - 'a';
        if (current->children[index] == nullptr) {
            current->children[index] = new TrieNode();
        }
        current = current->children[index];
    }
    current->isEndOfWord = true;
}

void Trie::insertText(const std::string& text) {
    std::string currentWord;
    for (unsigned char ch : text) {
        if (std::isalpha(ch)) {
            currentWord.push_back(static_cast<char>(std::tolower(ch)));
        } else if (!currentWord.empty()) {
            insert(currentWord);
            currentWord.clear();
        }
    }
    if (!currentWord.empty()) {
        insert(currentWord);
    }
}

bool Trie::search(const std::string& word) const {
    std::string clean = normalizeWord(word);
    if (clean.empty()) {
        return false;
    }

    const TrieNode* current = root_;
    for (char ch : clean) {
        int index = ch - 'a';
        if (current->children[index] == nullptr) {
            return false;
        }
        current = current->children[index];
    }
    return current->isEndOfWord;
}

void Trie::collectWords(const TrieNode* node,
                        std::string& currentPrefix,
                        std::vector<std::string>& results,
                        int maxSuggestions) const {
    if (node == nullptr || static_cast<int>(results.size()) >= maxSuggestions) {
        return;
    }

    if (node->isEndOfWord) {
        results.push_back(currentPrefix);
        if (static_cast<int>(results.size()) >= maxSuggestions) {
            return;
        }
    }

    for (int i = 0; i < ALPHABET_SIZE; ++i) {
        if (node->children[i] != nullptr) {
            currentPrefix.push_back(static_cast<char>('a' + i));
            collectWords(node->children[i], currentPrefix, results, maxSuggestions);
            currentPrefix.pop_back();
            if (static_cast<int>(results.size()) >= maxSuggestions) {
                return;
            }
        }
    }
}

std::vector<std::string> Trie::suggest(const std::string& prefix, int maxSuggestions) const {
    std::vector<std::string> results;
    std::string cleanPrefix = normalizeWord(prefix);
    if (cleanPrefix.empty() || maxSuggestions <= 0) {
        return results;
    }

    const TrieNode* current = root_;
    for (char ch : cleanPrefix) {
        int index = ch - 'a';
        if (current->children[index] == nullptr) {
            return results;
        }
        current = current->children[index];
    }

    std::string buffer = cleanPrefix;
    collectWords(current, buffer, results, maxSuggestions);
    return results;
}

void Trie::loadDefaultWords() {
    static const char* kStarterWords[] = {
        "algorithm", "algorithms", "array", "autocomplete",
        "binary", "buffer",
        "class", "command", "console", "cursor",
        "data", "database", "delete", "document", "doubly",
        "edit", "editor", "element", "exit",
        "file", "find", "function",
        "head", "hello", "help",
        "index", "insert",
        "linked", "list", "load",
        "memory", "mini",
        "node",
        "pointer", "prefix", "print", "process", "program", "programming", "project",
        "queue",
        "redo", "replace", "root",
        "save", "search", "stack", "stacks", "string", "structure", "structures", "suggest",
        "tail", "text", "tree", "trie",
        "undo",
        "word", "world"
    };

    for (const char* word : kStarterWords) {
        insert(word);
    }
}

void Trie::clear() {
    destroyNode(root_);
    root_ = new TrieNode();
}
