#include <iostream>
#include <fstream>
#include <string>
#include "addLine.h"
#include "LineList.h"
#include "Utils.h"
#include "history.h"
using namespace std;

// ----- 1. Type a line (added at the end) -----
static void typeLine() {
    string text;
    cout << "Type your line (or /back to cancel): ";
    getline(cin, text);

    if (text == "/back") {
        cout << "Cancelled." << endl;
        return;
    }

    lines.addAtEnd(text);
    recordAction(INSERT_LINE, lines.size(), "", text, newGroupId());
    cout << "Line added." << endl;
    lines.display();
}

// ----- 2. Insert a line at a position -----
static void insertLineAtPosition() {
    cout << "Insert at which line number (1 to " << lines.size() + 1 << ", 0 = back)? ";
    int pos = readNumber();

    if (pos == 0) {
        cout << "Cancelled." << endl;
        return;
    }
    if (pos < 1 || pos > lines.size() + 1) {
        cout << "Invalid line number." << endl;
        return;
    }

    string text;
    cout << "Type your line (or /back to cancel): ";
    getline(cin, text);

    if (text == "/back") {
        cout << "Cancelled." << endl;
        return;
    }

    lines.insertAt(pos, text);
    recordAction(INSERT_LINE, pos, "", text, newGroupId());
    cout << "Line inserted." << endl;
    lines.display();
}

// ----- 3. Add lines from a file -----
static void addFromFile() {
    string fileName;
    cout << "Enter file name (example: notes.txt, 0 = back): ";
    getline(cin, fileName);

    if (fileName == "0") {
        cout << "Cancelled." << endl;
        return;
    }

    // remove quotes if the user pasted a path like "C:\folder\notes.txt"
    if (fileName.length() >= 2 && fileName[0] == '"' && fileName[fileName.length() - 1] == '"') {
        fileName = fileName.substr(1, fileName.length() - 2);
    }

    ifstream file(fileName.c_str());
    if (!file) {
        cout << "Could not open \"" << fileName << "\"." << endl;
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
        cout << "If you typed it in VS Code or Notepad, save it first (Ctrl + S)." << endl;
        return;
    }

    cout << "File found (" << size << " bytes)." << endl;

    // 1) which part of the FILE do we take?
    cout << "Start reading from which line of the file (1 = from the beginning, 0 = back)? ";
    int fileStart = readNumber();
    if (fileStart == 0) {
        cout << "Cancelled." << endl;
        return;
    }

    // 2) where in the DOCUMENT do we put it?
    cout << "Insert starting at which line number of your document (1 to "
         << lines.size() + 1 << ", 0 = back)? ";
    int pos = readNumber();
    if (pos == 0) {
        cout << "Cancelled." << endl;
        return;
    }

    if (fileStart < 1) {
        cout << "Invalid file line number. Nothing was added." << endl;
        return;
    }
    if (pos < 1 || pos > lines.size() + 1) {
        cout << "Invalid line number. Nothing was added." << endl;
        return;
    }

    string line;
    int fileLine = 0;                        // which line of the file we are reading
    int added = 0;
    int group = newGroupId();                // one undo removes everything we add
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

        if (fileLine < fileStart) {
            continue;                        // skip the lines before the start line
        }

        lines.insertAt(pos + added, line);   // each new line goes after the previous one
        recordAction(INSERT_LINE, pos + added, "", line, group);
        added++;
    }

    if (added == 0) {
        cout << "The file has only " << fileLine << " lines, so nothing was added." << endl;
    } else {
        cout << added << " lines added (from file line " << fileStart
             << " onward) starting at line " << pos << "." << endl;
        lines.display();
    }
}

// ----- The Add/Insert menu: stays here until the user chooses 0 -----
void addLine() {
    int option = -1;

    while (option != 0) {
        cout << endl;
        cout << "  1. Type a line (added at the end)" << endl;
        cout << "  2. Insert a line at a position" << endl;
        cout << "  3. Add lines from a file" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option == 1) {
            typeLine();
        } else if (option == 2) {
            insertLineAtPosition();
        } else if (option == 3) {
            addFromFile();
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}