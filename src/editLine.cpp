#include <iostream>
#include <string>
#include "editLine.h"
#include "LineList.h"
#include "Utils.h"
using namespace std;

void editLine() {
    if (lines.size() == 0) {
        cout << "The document is empty. Add a line first." << endl;
        return;
    }

    lines.display();                 // show the lines so the user can pick one

    cout << "Which line number do you want to edit (1 to " << lines.size() << ")? ";
    int pos = readNumber();

    if (pos < 1 || pos > lines.size()) {
        cout << "Invalid line number." << endl;
        return;
    }

    cout << "Current text: " << lines.getAt(pos) << endl;
    cout << "Type the new text: ";
    string newText;
    getline(cin, newText);

    lines.editAt(pos, newText);
    cout << "Line " << pos << " edited." << endl;

    lines.display();
}