#include <iostream>
#include <string>
#include "addLine.h"
#include "editLine.h"
#include "Utils.h"
using namespace std;

void showMenu() {
    cout << endl;
    cout << "              === MINI TEXT EDITOR ===" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "  1. Add/Insert Line   2. Edit Line     3. Delete Line" << endl;
    cout << "  4. Undoo             5. Redo          6. Autocomplete" << endl;
    cout << "  7. Find & Replace    8. Word Count    9. Sort Lines" << endl;
    cout << " 10. Save/Load         0. Exit" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "Enter choice: ";
}

// Features that are implemented  yet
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
            case 2:  editLine();     break;
            case 3:  comingSoon("Delete Line");    break;
            case 4:  comingSoon("Undo");           break;
            case 5:  comingSoon("Redo");           break;
            case 6:  comingSoon("Autocomplete");   break;
            case 7:  comingSoon("Find & Replace"); break;
            case 8:  comingSoon("Word Count");     break;
            case 9:  comingSoon("Sort Lines");     break;
            case 10: comingSoon("Save/Load");      break;
            case 0:  cout << "Goodbye!" << endl;   break;
            default: cout << "Invalid choice, please try again." << endl;
        }
    }

    return 0;
}