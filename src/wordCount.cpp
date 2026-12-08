#include <iostream>
#include "wordCount.h"
#include "LineList.h"
using namespace std;

void wordCount() {
    cout << endl;
    cout << "--- Word Count ---" << endl;
    cout << "Lines:      " << lines.size() << endl;
    cout << "Words:      " << lines.totalWords() << endl;
    cout << "Characters: " << lines.totalChars() << endl;
    cout << "------------------" << endl;
}