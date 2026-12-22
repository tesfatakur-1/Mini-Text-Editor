#include <iostream>
#include <string>
#include "editLine.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

// ----- 1. Retype the whole line -----
static void retypeLine() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;                              // 0 = back, -1 = invalid
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;
    cout << "Type the new text (or /back to cancel): ";
    string newText;
    getline(cin, newText);

    if (newText == "/back") {
        cout << "Cancelled." << endl;
        return;
    }

    recordAction(EDIT_LINE, pos, text, newText, newGroupId());   // save for undo
    lines.editAt(pos, newText);
    cout << "Line " << pos << " edited." << endl;
}

// ----- 2. Replace a word inside a line -----
static void replaceWord() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;

    string oldWord, newWord;
    cout << "Word to replace (or /back to cancel): ";
    getline(cin, oldWord);
    if (oldWord == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (oldWord.empty()) {
        cout << "You did not type a word." << endl;
        return;
    }

    cout << "Replace it with (or /back to cancel): ";
    getline(cin, newWord);
    if (newWord == "/back") {
        cout << "Cancelled." << endl;
        return;
    }

    size_t index = text.find(oldWord);       // where the word starts in the line
    if (index == string::npos) {             // npos means "not found"
        cout << "The word \"" << oldWord << "\" was not found in line " << pos << "." << endl;
        return;
    }

    string oldText = text;                   // keep the old line for undo
    text.replace(index, oldWord.length(), newWord);   // only the first match is replaced
    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
    cout << "Word replaced in line " << pos << "." << endl;
}

// ----- 3. Insert words into a line (between existing words) -----

// number of words in a text (a word = letters between spaces)
static int countWords(string text) {
    int words = 0;
    bool inWord = false;
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == ' ' || text[i] == '\t') {
            inWord = false;
        } else if (!inWord) {
            inWord = true;
            words++;
        }
    }
    return words;
}

// index in the text where word number n starts (1 = first word)
static size_t wordStart(string text, int n) {
    int words = 0;
    bool inWord = false;
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == ' ' || text[i] == '\t') {
            inWord = false;
        } else if (!inWord) {
            inWord = true;
            words++;
            if (words == n) {
                return i;
            }
        }
    }
    return text.length();                    // n is after the last word
}

// print the words with their numbers, like:  (1) hello (2) world
static void showWords(string text) {
    cout << "Words:        ";
    int number = 0;
    bool inWord = false;
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == ' ' || text[i] == '\t') {
            if (inWord) {
                cout << " ";
            }
            inWord = false;
        } else {
            if (!inWord) {
                inWord = true;
                number++;
                cout << "(" << number << ") ";
            }
            cout << text[i];
        }
    }
    cout << endl;
}

static void insertWords() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;
    int total = countWords(text);
    if (total > 0) {
        showWords(text);
    }

    cout << "Insert before which word number (1 to " << total + 1 << ", "
         << total + 1 << " = at the end, 0 = back)? ";
    int n = readNumber();
    if (n == 0) {
        cout << "Cancelled." << endl;
        return;
    }
    if (n < 1 || n > total + 1) {
        cout << "Invalid word number." << endl;
        return;
    }

    cout << "Type the words to insert (or /back to cancel): ";
    string words;
    getline(cin, words);
    if (words == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (words.empty()) {
        cout << "You did not type any words." << endl;
        return;
    }

    string oldText = text;                   // keep the old line for undo
    if (n <= total) {
        text.insert(wordStart(text, n), words + " ");     // put the words in front of word n
    } else if (text.empty() || text[text.length() - 1] == ' ') {
        text = text + words;                              // at the end
    } else {
        text = text + " " + words;                        // at the end, with a space between
    }

    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
    cout << "Words inserted in line " << pos << "." << endl;
}

// ----- The Edit menu: stays here until the user chooses 0 -----
void editLine() {
    int option = -1;

    while (option != 0) {
        if (lines.size() == 0) {
            cout << "The document is empty. Add a line first." << endl;
            return;
        }

        lines.display();                     // show the lines so the user can pick one

        cout << endl;
        cout << "  1. Retype the whole line" << endl;
        cout << "  2. Replace a word in a line" << endl;
        cout << "  3. Insert words into a line" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            retypeLine();
        } else if (option == 2) {
            replaceWord();
        } else if (option == 3) {
            insertWords();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}