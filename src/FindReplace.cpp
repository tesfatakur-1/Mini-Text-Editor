#include <iostream>
#include <string>
#include <cctype>
#include "findReplace.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

// are two characters the same? (optionally ignoring capital letters)
static bool sameChar(char a, char b, bool ignoreCase) {
    if (ignoreCase) {
        return tolower((unsigned char)a) == tolower((unsigned char)b);
    }
    return a == b;
}

// Our own search: look for 'word' inside 'text', starting at index 'from'.
// Returns the index where it starts, or -1 if it is not found.
static int searchIn(string text, string word, int from, bool ignoreCase) {
    int n = text.length();
    int m = word.length();

    for (int i = from; i + m <= n; i++) {        // try every starting place
        int j = 0;
        while (j < m && sameChar(text[i + j], word[j], ignoreCase)) {
            j++;                                 // letters match so far
        }
        if (j == m) {
            return i;                            // all letters matched
        }
    }
    return -1;
}

// how many times does the word appear in the text?
static int countMatches(string text, string word, bool ignoreCase) {
    int count = 0;
    int from = 0;
    while (true) {
        int found = searchIn(text, word, from, ignoreCase);
        if (found == -1) {
            break;
        }
        count++;
        from = found + word.length();            // continue after this match
    }
    return count;
}

// build a new text where every match of 'word' is replaced by 'newWord'
static string replaceAllInText(string text, string word, string newWord, bool ignoreCase) {
    string result = "";
    int from = 0;
    while (true) {
        int found = searchIn(text, word, from, ignoreCase);
        if (found == -1) {
            break;
        }
        result = result + text.substr(from, found - from) + newWord;
        from = found + word.length();
    }
    result = result + text.substr(from);         // the rest of the text
    return result;
}

// 1 = ignore capital letters, 2 = exact match, 0 = invalid / cancelled
static int askIgnoreCase() {
    cout << "Ignore capital letters? (1 = yes, 2 = no, 0 = back): ";
    int choice = readNumber();
    if (choice == 0) {
        cout << "Cancelled." << endl;
        return 0;
    }
    if (choice != 1 && choice != 2) {
        cout << "Invalid choice." << endl;
        return 0;
    }
    return choice;
}

// ----- 1. Find a word in all lines -----
static void findWord() {
    string word;
    cout << "Word to find (or /back to cancel): ";
    getline(cin, word);
    if (word == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (word.empty()) {
        cout << "You did not type a word." << endl;
        return;
    }

    int choice = askIgnoreCase();
    if (choice == 0) {
        return;
    }
    bool ignoreCase = (choice == 1);

    // linear search: look at every line, one after the other
    int lineNo = 1;
    int totalMatches = 0;
    int linesWithMatches = 0;
    Node* current = lines.getHead();
    while (current != NULL) {
        int matches = countMatches(current->text, word, ignoreCase);
        if (matches > 0) {
            cout << "Line " << lineNo << " (" << matches << "x): " << current->text << endl;
            totalMatches += matches;
            linesWithMatches++;
        }
        current = current->next;
        lineNo++;
    }

    if (totalMatches == 0) {
        cout << "\"" << word << "\" was not found." << endl;
    } else {
        cout << "Found " << totalMatches << " time(s) in " << linesWithMatches << " line(s)." << endl;
    }
}

// ----- 2. Find and replace: the user chooses which line to change -----

// text -> number, or -1 if the text is not a number
static int toNumber(string text) {
    if (text.empty() || text.length() > 6) {
        return -1;
    }
    int number = 0;
    for (size_t i = 0; i < text.length(); i++) {
        if (!isdigit((unsigned char)text[i])) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}

// lower-case copy of a text (so the user can type "all", "ALL" or "All")
static string toLowerText(string text) {
    for (size_t i = 0; i < text.length(); i++) {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
    return text;
}

// print every line that contains the word (one linear search through the list)
// returns how many lines contain it
static int listMatches(string word, bool ignoreCase) {
    int lineNo = 1;
    int linesWithMatches = 0;
    Node* current = lines.getHead();
    while (current != NULL) {
        int matches = countMatches(current->text, word, ignoreCase);
        if (matches > 0) {
            cout << "  Line " << lineNo << " (" << matches << "x): " << current->text << endl;
            linesWithMatches++;
        }
        current = current->next;
        lineNo++;
    }
    return linesWithMatches;
}

// replace the word in ONE line (the user's choice); returns true if something changed
static bool replaceInLine(int lineNo, string word, string newWord, bool ignoreCase) {
    string oldText = lines.getAt(lineNo);
    if (countMatches(oldText, word, ignoreCase) == 0) {
        return false;
    }
    string newText = replaceAllInText(oldText, word, newWord, ignoreCase);
    lines.editAt(lineNo, newText);
    recordAction(EDIT_LINE, lineNo, oldText, newText, newGroupId());   // its own undo step
    cout << "Line " << lineNo << " is now: " << newText << endl;
    return true;
}

int findWordInDocument(const string& word, bool ignoreCase) {
    int totalMatches = 0;
    Node* current = lines.getHead();
    while (current != NULL) {
        totalMatches += countMatches(current->text, word, ignoreCase);
        current = current->next;
    }
    return totalMatches;
}

int replaceAllInDocument(const string& word, const string& newWord, bool ignoreCase, int& changedLines) {
    int group = newGroupId();
    int lineNo = 1;
    int replaced = 0;
    changedLines = 0;

    Node* current = lines.getHead();
    while (current != NULL) {
        int matches = countMatches(current->text, word, ignoreCase);
        if (matches > 0) {
            string oldText = current->text;
            string newText = replaceAllInText(oldText, word, newWord, ignoreCase);
            current->text = newText;
            recordAction(EDIT_LINE, lineNo, oldText, newText, group);
            replaced += matches;
            changedLines++;
        }
        current = current->next;
        lineNo++;
    }
    return replaced;
}

// replace the word in EVERY line that contains it (one undo brings all of them back)
static void replaceInAllLines(string word, string newWord, bool ignoreCase) {
    int changedLines = 0;
    int replaced = replaceAllInDocument(word, newWord, ignoreCase, changedLines);

    cout << "Replaced " << replaced << " time(s) in " << changedLines << " line(s)." << endl;
    lines.display();
}

static void replaceWordMenu() {
    string word, newWord;
    cout << "Word to find (or /back to cancel): ";
    getline(cin, word);
    if (word == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (word.empty()) {
        cout << "You did not type a word." << endl;
        return;
    }

    cout << "Replace it with (or /back to cancel): ";
    getline(cin, newWord);
    if (newWord == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (newWord.empty()) {
        cout << "You did not type a replacement. (Use Delete > Delete a word to remove words.)" << endl;
        return;
    }

    int choice = askIgnoreCase();
    if (choice == 0) {
        return;
    }
    bool ignoreCase = (choice == 1);

    bool firstTime = true;
    while (true) {
        cout << endl << "\"" << word << "\" was found in these lines:" << endl;
        int found = listMatches(word, ignoreCase);

        if (found == 0) {
            if (firstTime) {
                cout << "  (nowhere) - nothing to replace." << endl;
            } else {
                cout << "  (no more lines)" << endl;
            }
            return;
        }
        firstTime = false;

        cout << "Replace in which line? (line number, all = every line above, 0 = back): ";
        string answer;
        getline(cin, answer);
        answer = toLowerText(answer);

        if (answer == "0" || answer == "/back") {
            cout << "Cancelled." << endl;
            return;
        }
        if (answer == "all") {
            replaceInAllLines(word, newWord, ignoreCase);
            return;
        }

        int lineNo = toNumber(answer);
        if (lineNo < 1 || lineNo > lines.size()) {
            cout << "Invalid answer. Type a line number from the list, \"all\", or 0." << endl;
        } else if (!replaceInLine(lineNo, word, newWord, ignoreCase)) {
            cout << "Line " << lineNo << " does not contain \"" << word << "\"." << endl;
        }
        // then we show the remaining lines and ask again
    }
}

// ----- The Find & Replace menu: stays here until the user chooses 0 -----
void findReplace() {
    int option = -1;

    while (option != 0) {
        if (lines.size() == 0) {
            cout << "The document is empty. Add a line first." << endl;
            return;
        }

        cout << endl;
        cout << "  1. Find a word" << endl;
        cout << "  2. Find and replace a word" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            findWord();
        } else if (option == 2) {
            replaceWordMenu();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}