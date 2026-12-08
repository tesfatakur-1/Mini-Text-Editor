#include <iostream>
#include <string>
#include "editLine.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

void editLine() {
    if (lines.size() == 0) {
        cout << "The document is empty. Add a line first." << endl;
        return;
    }

    lines.display();                 // show the lines so the user can pick one

    cout << endl;
    cout << "  1. Retype the whole line" << endl;
    cout << "  2. Replace a word in a line" << endl;
    cout << "Choose: ";
    int option = readNumber();

    if (option != 1 && option != 2) {
        cout << "Invalid option." << endl;
        return;
    }

    cout << "Which line number (1 to " << lines.size() << ")? ";
    int pos = readNumber();

    if (pos < 1 || pos > lines.size()) {
        cout << "Invalid line number." << endl;
        return;
    }

    string text = lines.getAt(pos);
    cout << "Current text: " << text << endl;

    if (option == 1) {
        // ----- Retype the whole line -----
        cout << "Type the new text: ";
        string newText;
        getline(cin, newText);

        recordAction(EDIT_LINE, pos, text, newText, newGroupId());
        lines.editAt(pos, newText);
        cout << "Line " << pos << " edited." << endl;
    }
    else {
        // ----- Replace a word inside the line -----
        string oldWord, newWord;
        cout << "Word to replace: ";
        getline(cin, oldWord);
        cout << "Replace it with: ";
        getline(cin, newWord);

        if (oldWord.empty()) {
            cout << "You did not type a word." << endl;
            return;
        }

        size_t index = text.find(oldWord);       // where the word starts in the line
        if (index == string::npos) {             // npos means "not found"
            cout << "The word \"" << oldWord << "\" was not found in line " << pos << "." << endl;
            return;
        }

        string oldText = text;                            // keep the old line for undo
        text.replace(index, oldWord.length(), newWord);   // only the first match is replaced
        lines.editAt(pos, text);
        recordAction(EDIT_LINE, pos, oldText, text, newGroupId());
        cout << "Word replaced in line " << pos << "." << endl;
    }

    lines.display();
}