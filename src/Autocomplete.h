#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include "Trie.h"

// Autocomplete feature: word suggestions from a trie
void autocomplete();

// Populate a Trie with built-in words and all words from the current document
void buildTrieFromDocument(Trie& targetTrie);

#endif