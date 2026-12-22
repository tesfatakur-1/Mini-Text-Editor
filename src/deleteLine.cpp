#include <iostream>
#include <string>
#include "deleteLine.h"
#include "LineList.h"
#include "Utils.h"
#include "history.h"
using namespace std;

// ----- 1. Delete the whole line (remove the node from the list) -----
static void deleteWholeLine() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;                              // 0 = back, -1 = invalid
    }

    string text = lines.getAt(pos);
    cout << "Deleting: " << text << endl;
    recordAction(DELETE_LINE, pos, text, "", newGroupId());   // save for undo
    lines.deleteAt(pos);
    cout << "Line " << pos << " deleted." << endl;
}

// ----- 2. Delete a word (the node stays, only its text changes) -----
static void deleteWord() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;
    cout << "Word to delete (or /back to cancel): ";
    string word;
    getline(cin, word);

    if (word == "/back") {
        cout << "Cancelled." << endl;
        return;
    }
    if (word.empty()) {
        cout << "You did not type a word." << endl;
        return;
    }

    size_t index = text.find(word);          // where the word starts in the line
    if (index == string::npos) {             // npos means "not found"
        cout << "The word \"" << word << "\" was not found in line " << pos << "." << endl;
        return;
    }

    size_t length = word.length();
    // also remove one neighbouring space so we do not leave a double space
    if (index + length < text.length() && text[index + length] == ' ') {
        length++;                            // space after the word
    } else if (index > 0 && text[index - 1] == ' ') {
        index--;                             // space before the word
        length++;
    }

    string oldText = text;                   // keep the old line for undo
    text.erase(index, length);               // only the first match is deleted
    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
    cout << "Word deleted from line " << pos << "." << endl;
}

// ----- 3. Delete characters by position and length -----
static void deleteCharacters() {
    int pos = askLineNumber();
    if (pos < 1) {
        return;
    }

    string text = lines.getAt(pos);
    if (text.length() == 0) {
        cout << "This line is empty. Nothing to delete." << endl;
        return;
    }

    cout << "Current text: " << text << endl;
    cout << "Start at which character (1 to " << text.length() << ", 0 = back)? ";
    int start = readNumber();
    if (start == 0) {
        cout << "Cancelled." << endl;
        return;
    }

    cout << "How many characters to delete (0 = back)? ";
    int howMany = readNumber();
    if (howMany == 0) {
        cout << "Cancelled." << endl;
        return;
    }

    if (start < 1 || start > (int)text.length() || howMany < 1) {
        cout << "Invalid position or length." << endl;
        return;
    }

    string oldText = text;                   // keep the old line for undo
    text.erase(start - 1, howMany);          // erase() stops at the end of the line if howMany is too big
    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
    cout << "Characters deleted from line " << pos << "." << endl;
}

// ----- The Delete menu: stays here until the user chooses 0 -----
void deleteLine() {
    int option = -1;

    while (option != 0) {
        if (lines.size() == 0) {
            cout << "The document is empty. Nothing to delete." << endl;
            return;
        }

        lines.display();                     // show the lines so the user can pick one

        cout << endl;
        cout << "  1. Delete the whole line" << endl;
        cout << "  2. Delete a word in a line" << endl;
        cout << "  3. Delete characters (start position + length)" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            deleteWholeLine();
        } else if (option == 2) {
            deleteWord();
        } else if (option == 3) {
            deleteCharacters();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}