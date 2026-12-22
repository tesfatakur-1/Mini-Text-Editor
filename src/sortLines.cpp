#include <iostream>
#include <string>
#include "sortLines.h"
#include "LineList.h"
#include "Utils.h"
#include "history.h"
using namespace std;

// The Sort menu: stays here until the user chooses 0
void sortLines() {
    int option = -1;

    while (option != 0) {
        if (lines.size() < 2) {
            cout << "You need at least 2 lines to sort." << endl;
            return;
        }

        lines.display();

        cout << endl;
        cout << "  1. Alphabetical, A to Z (by first letter, then the next letters)" << endl;
        cout << "  2. Alphabetical, Z to A" << endl;
        cout << "  3. By length, shortest line first" << endl;
        cout << "  4. By length, longest line first" << endl;
        cout << "  0. Back to main menu" << endl;
        cout << "Choose: ";
        option = readNumber();

        if (option >= 1 && option <= 4) {
            string before = lines.allText();         // keep the old order for undo
            lines.sort(option);
            string after = lines.allText();

            if (before == after) {
                cout << "The lines were already in that order." << endl;
            } else {
                recordAction(SORT_LINES, 0, before, after, newGroupId());
                cout << "Lines sorted." << endl;
            }
        } else if (option != 0) {
            cout << "Invalid option." << endl;
        }
    }
}