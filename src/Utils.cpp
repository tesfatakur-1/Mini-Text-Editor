#include <iostream>
#include "Utils.h"
using namespace std;

int readNumber() {
    int number;
    cin >> number;

    if (cin.fail()) {
        cin.clear();
        number = -1;
    }

    cin.ignore(1000, '\n');
    return number;
}