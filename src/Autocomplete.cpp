#include <iostream>
#include <string>
#include <cctype>
#include "autocomplete.h"
#include "Trie.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

// The trie that holds all the words we can suggest
Trie wordTrie;

// A small built-in word list, so suggestions work even with an empty document
static const string builtInWords[] = {
    "problem", "process", "product", "professor", "program", "progress",
    "project", "protect", "provide", "data", "structure", "stack", "queue",
    "linked", "list", "node", "tree", "trie", "graph", "sort", "sorting",
    "search", "algorithm", "array", "editor", "text", "line", "word",
    "undo", "redo", "insert", "delete", "edit", "find", "replace", "file",
    "save", "load", "memory", "pointer", "function", "class", "object",
    "student", "teacher", "university", "course", "computer", "software",
    "simple", "easy", "test"
};

// Add every word of a text to a target trie (words = groups of letters)
static void addWordsOfTo(Trie& targetTrie, string text) {
    string word = "";
    for (size_t i = 0; i <= text.length(); i++) {
        char c = (i < text.length()) ? text[i] : ' ';
        if (isalpha((unsigned char)c)) {
            word = word + (char)tolower((unsigned char)c);
        } else {
            if (word.length() >= 2) {
                targetTrie.insert(word);
            }
            word = "";
        }
    }
}

// Populate a trie: built-in words + every word of the document
void buildTrieFromDocument(Trie& targetTrie) {
    targetTrie.clear();

    int total = sizeof(builtInWords) / sizeof(builtInWords[0]);
    for (int i = 0; i < total; i++) {
        targetTrie.insert(builtInWords[i]);
    }

    Node* current = lines.getHead();         // walk through all lines once
    while (current != NULL) {
        addWordsOfTo(targetTrie, current->text);
        current = current->next;
    }
}

// Rebuild the global trie from the current document
static void buildTrie() {
    buildTrieFromDocument(wordTrie);
}

// Find and print up to 10 suggestions. Returns how many were found.
static int getSuggestions(string prefix, string results[]) {
    string lowerPrefix = "";
    for (size_t i = 0; i < prefix.length(); i++) {
        lowerPrefix = lowerPrefix + (char)tolower((unsigned char)prefix[i]);
    }

    string all[11];
    int n = wordTrie.suggest(lowerPrefix, all, 11);

    int count = 0;
    for (int i = 0; i < n; i++) {
        if (all[i] != lowerPrefix && count < 10) {   // do not suggest the word that is already typed
            results[count] = all[i];
            count++;
        }
    }

    if (count == 0) {
        cout << "No suggestions for \"" << prefix << "\"." << endl;
    } else {
        cout << "Suggestions:" << endl;
        for (int i = 0; i < count; i++) {
            cout << "  " << i + 1 << ". " << results[i] << endl;
        }
    }
    return count;
}

// ----- 1. Show suggestions for the beginning of a word -----
static void showSuggestions() {
    string prefix;
    cout << "Type the beginning of a word (0 = back): ";
    getline(cin, prefix);

    if (prefix == "0") {
        cout << "Cancelled." << endl;
        return;
    }
    if (prefix.empty()) {
        cout << "You did not type anything." << endl;
        return;
    }

    string results[10];
    getSuggestions(prefix, results);
}

// ----- 2. Complete the last word of a line -----
static void completeLine() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;

    // the letters at the end of the line are the part we try to complete
    int start = text.length();
    while (start > 0 && isalpha((unsigned char)text[start - 1])) {
        start--;
    }
    string fragment = text.substr(start);

    if (fragment.empty()) {
        cout << "The line does not end with the beginning of a word." << endl;
        return;
    }

    cout << "Completing: \"" << fragment << "\"" << endl;
    string results[10];
    int count = getSuggestions(fragment, results);
    if (count == 0) {
        return;
    }

    cout << "Choose a number (0 = back): ";
    int choice = readNumber();
    if (choice == 0) {
        cout << "Cancelled." << endl;
        return;
    }
    if (choice < 1 || choice > count) {
        cout << "Invalid choice." << endl;
        return;
    }

    string word = results[choice - 1];
    if (isupper((unsigned char)fragment[0])) {
        word[0] = (char)toupper((unsigned char)word[0]);    // keep the capital letter
    }

    string oldText = text;                   // keep the old line for undo
    text = text.substr(0, start) + word;
    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
    cout << "Line " << pos << " completed: " << text << endl;
}

// ----- The Autocomplete menu: stays here until the user chooses 0 -----
void autocomplete() {
    buildTrie();                             // the document may have changed since last time

    int option = -1;
    while (option != 0) {
        cout << endl;
        cout << "  1. Show suggestions for the beginning of a word" << endl;
        cout << "  2. Complete the last word of a line" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            showSuggestions();
        } else if (option == 2) {
            completeLine();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}