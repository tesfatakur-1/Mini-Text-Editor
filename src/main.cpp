#include <iostream>
#include <string>
#include "addLine.h"
#include "editLine.h"
#include "deleteLine.h"
#include "history.h"
#include "wordCount.h"
#include "sortLines.h"
#include "autocomplete.h"
#include "findReplace.h"
#include "saveLoad.h"
#include "benchmark.h"
#include "utils.h"
using namespace std;

void showMenu() {
    cout << endl;
    cout << "              === MINI TEXT EDITOR ===" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "  1. Add/Insert Line   2. Edit Line     3. Delete Line" << endl;
    cout << "  4. Undo              5. Redo          6. Autocomplete" << endl;
    cout << "  7. Find & Replace    8. Word Count    9. Sort Lines" << endl;
    cout << " 10. Save/Load        11. Benchmark     0. Exit" << endl;
    cout << "-------------------------------------------------------------" << endl;
    cout << "Enter choice: ";
}

// Features that are not written yet
void comingSoon(string name) {
    cout << "[" << name << "] - coming soon" << endl;
}

int main(int argc, char* argv[]) {
    bool runBench = false;
    double sortTimeoutMs = 5000.0;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--benchmark" || arg == "-b") {
            runBench = true;
        } else if (arg == "--no-sort-timeout") {
            sortTimeoutMs = 0.0;
        } else if (arg.rfind("--sort-timeout=", 0) == 0) {
            sortTimeoutMs = stod(arg.substr(15));
        }
    }

    if (runBench) {
        runBenchmark(sortTimeoutMs);
        return 0;
    }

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
            case 6:  autocomplete();               break;
            case 7:  findReplace();                break;
            case 8:  wordCount();                  break;
            case 9:  sortLines();                  break;
            case 10: saveLoad();                   break;
            case 11: runBenchmark();               break;
            case 0:  cout << "Goodbye!" << endl;   break;
            default: cout << "Invalid choice, please try again." << endl;
        }
    }

    return 0;
}