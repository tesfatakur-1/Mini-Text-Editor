#include <iostream>
#include "Utils.h"
#include "LineList.h"
using namespace std;

int readNumber() {
    int number;
    cin >> number;
    if (cin.fail()) {
        cin.clear();
        number = -1;
    }
    cin.ignore(1000, '\n');          // throw away the rest of the line
    return number;
}

int askLineNumber() {
    cout << "Which line number (1 to " << lines.size() << ", 0 = back)? ";
    int pos = readNumber();

    if (pos == 0) {
        cout << "Cancelled." << endl;
        return 0;
    }
    if (pos < 1 || pos > lines.size()) {
        cout << "Invalid line number." << endl;
        return -1;
    }
    return pos;
}