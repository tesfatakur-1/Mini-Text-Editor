#ifndef FINDREPLACE_H
#define FINDREPLACE_H

#include <string>

// Find & Replace feature: linear search through all lines
void findReplace();

// Non-printing helpers for programmatic search/replace and benchmarking
int findWordInDocument(const std::string& word, bool ignoreCase);
int replaceAllInDocument(const std::string& word, const std::string& newWord, bool ignoreCase, int& changedLines);

#endif