#include <iostream>
#include <fstream>
#include <string>
#include "addLine.h"
#include "LineList.h"
#include "utils.h"
#include "history.h"
using namespace std;

void addLine() {
    cout << endl;
    cout << "  1. Type a line (added at the end)" << endl;
    cout << "  2. Insert a line at a position" << endl;
    cout << "  3. Add lines from a file" << endl;
    cout << "Choose: ";
    int option = readNumber();

    if (option == 1) {
        string text;
        cout << "Type your line: ";
        getline(cin, text);
        lines.addAtEnd(text);
        recordAction(INSERT_LINE, lines.size(), "", text, newGroupId());
        cout << "Line added." << endl;
    }
    else if (option == 2) {
        cout << "Insert at which line number (1 to " << lines.size() + 1 << ")? ";
        int pos = readNumber();
        string text;
        cout << "Type your line: ";
        getline(cin, text);
        if (lines.insertAt(pos, text)) {
            recordAction(INSERT_LINE, pos, "", text, newGroupId());
            cout << "Line inserted." << endl;
        } else {
            cout << "Invalid line number." << endl;
        }
    }
    else if (option == 3) {
        string fileName;
        cout << "Enter file name (example: notes.txt): ";
        getline(cin, fileName);

        ifstream file(fileName.c_str());
        if (!file) {
            cout << "Could not open the file." << endl;
        } else {
            cout << "Insert the file's lines starting at which line number (1 to "
                 << lines.size() + 1 << ")? ";
            int pos = readNumber();

            if (pos < 1 || pos > lines.size() + 1) {
                cout << "Invalid line number. Nothing was added." << endl;
            } else {
                string line;
                int added = 0;
                int group = newGroupId();                // one undo removes the whole file
                while (getline(file, line)) {
                    lines.insertAt(pos + added, line);   // each new line goes after the previous one
                    recordAction(INSERT_LINE, pos + added, "", line, group);
                    added++;
                }
                cout << added << " lines added starting at line " << pos << "." << endl;
            }
            file.close();
        }
    }
    else {
        cout << "Invalid option." << endl;
    }

    lines.display();                 // show the document after every add
}