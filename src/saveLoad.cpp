#include <iostream>
#include <fstream>
#include <string>
#include "saveLoad.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

// remove quotes around a pasted path, and add ".txt" if the name has no extension
static string cleanFileName(string name) {
    if (name.length() >= 2 && name[0] == '"' && name[name.length() - 1] == '"') {
        name = name.substr(1, name.length() - 2);
    }
    if (name.find('.') == string::npos) {
        name = name + ".txt";
    }
    return name;
}

// ----- 1. Save the document to a file -----
static void saveFile() {
    if (lines.size() == 0) {
        cout << "The document is empty. Nothing to save." << endl;
        return;
    }

    string name;
    cout << "File name to save (example: mytext.txt, 0 = back): ";
    getline(cin, name);
    if (name == "0") {
        cout << "Cancelled." << endl;
        return;
    }
    if (name.empty()) {
        cout << "You did not type a file name." << endl;
        return;
    }
    name = cleanFileName(name);

    // does the file already exist? then ask before replacing it
    ifstream check(name.c_str());
    if (check) {
        check.close();
        cout << "\"" << name << "\" already exists. Overwrite it? (1 = yes, 0 = no): ";
        int answer = readNumber();
        if (answer != 1) {
            cout << "Cancelled." << endl;
            return;
        }
    }

    ofstream out(name.c_str());
    if (!out) {
        cout << "Could not create \"" << name << "\". Check the name and the folder." << endl;
        return;
    }

    // walk through the list once and write one line of the file for each node
    Node* current = lines.getHead();
    while (current != NULL) {
        out << current->text << "\n";
        current = current->next;
    }
    out.close();

    cout << "Saved " << lines.size() << " lines to \"" << name << "\"." << endl;
}

// ----- 2. Load a file (it replaces the current document) -----
static void loadFile() {
    string name;
    cout << "File name to load (example: mytext.txt, 0 = back): ";
    getline(cin, name);
    if (name == "0") {
        cout << "Cancelled." << endl;
        return;
    }
    if (name.empty()) {
        cout << "You did not type a file name." << endl;
        return;
    }
    name = cleanFileName(name);

    ifstream file(name.c_str());
    if (!file) {
        cout << "Could not open \"" << name << "\"." << endl;
        cout << "The file must be in the folder where you started the program," << endl;
        cout << "or type its full path (example: C:\\Users\\hp\\Desktop\\notes.txt)." << endl;
        return;
    }

    // check the size first, so we can tell "empty file" from other problems
    file.seekg(0, ios::end);
    long size = (long)file.tellg();
    file.seekg(0, ios::beg);
    if (size == 0) {
        cout << "The file was found but it is EMPTY (0 bytes)." << endl;
        return;
    }

    // loading throws away the current document, so ask first
    if (lines.size() > 0) {
        cout << "Loading replaces the current document (" << lines.size() << " lines)." << endl;
        cout << "Save it first if you need it. Continue? (1 = yes, 0 = no): ";
        int answer = readNumber();
        if (answer != 1) {
            cout << "Cancelled." << endl;
            return;
        }
    }

    lines.clear();                           // start with an empty document

    string line;
    int fileLine = 0;
    while (getline(file, line)) {
        fileLine++;
        // remove the invisible UTF-8 mark some editors put at the start of a file
        if (fileLine == 1 && line.length() >= 3 && line.substr(0, 3) == "\xEF\xBB\xBF") {
            line.erase(0, 3);
        }
        // remove the extra carriage return of Windows line endings
        if (!line.empty() && line[line.length() - 1] == '\r') {
            line.erase(line.length() - 1);
        }
        lines.addAtEnd(line);
    }

    clearHistory();                          // a new document starts with an empty undo history

    cout << "Loaded " << lines.size() << " lines from \"" << name << "\"." << endl;
    cout << "(The undo history was cleared.)" << endl;
    lines.display();
}

// ----- The Save/Load menu: stays here until the user chooses 0 -----
void saveLoad() {
    int option = -1;

    while (option != 0) {
        cout << endl;
        cout << "  1. Save the document to a file" << endl;
        cout << "  2. Load a file (replaces the document)" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            saveFile();
        } else if (option == 2) {
            loadFile();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}