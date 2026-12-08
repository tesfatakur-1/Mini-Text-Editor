#include <iostream>
#include <string>
#include "addLine.h"
#include "editLine.h"
#include "deleteLine.h"
#include "history.h"
#include "wordCount.h"
#include "sortLines.h"
#include "Utils.h"
using namespace std;

void showMenu() {
    cout << endl;

    cout << "              === MINI TEXT EDITOR ===" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "  1. Add/Insert Line   2. Edit Line     3. Delete Line" << endl;
    cout << "  4. Undo              5. Redo          6. Word Count" << endl;
    cout << "  7. Sort Lines   8. Autocomplete       9. Find And Replace" << endl;
    cout << " 10. Save/Load         0. Exit" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "Enter choice: ";
}

// Features that are not written yet
void comingSoon(string name) {
    cout << "[" << name << "] - coming soon" << endl;
}

int main() {
    int choice = -1;

    while (choice != 0) {
        showMenu();
        choice = readNumber();

        switch (choice) {
            case 1:  addLine();                    break;
            case 2:  editLine();                   break;
            case 3:  deleteLine();                 break;
            case 4:  undo();                       break;
            case 5:  redo();                       break;
            case 6:  wordCount();                  break;
            case 7:  sortLines();                  break;
            case 8:  comingSoon("Autocomplete");   break;
            case 9:  comingSoon("Find & Replace"); break;
            case 10: comingSoon("Save/Load");      break;
            case 0:  cout << "Goodbye!" << endl;   break;
            default: cout << "Invalid choice, please try again." << endl;
        }
    }

    return 0;
}