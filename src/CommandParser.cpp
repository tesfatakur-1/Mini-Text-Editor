#include "CommandParser.h"

#include <cctype>
#include <sstream>
#include <vector>

CommandParser::CommandParser(TextEditor& editor) : editor_(editor) {}

std::string CommandParser::trim(const std::string& str) {
    std::size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    std::size_t end = str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

bool CommandParser::readLine(std::istream& in, std::string& outLine) {
    return static_cast<bool>(std::getline(in, outLine));
}

bool CommandParser::readInt(std::istream& in, int& outValue) {
    std::string raw;
    if (!readLine(in, raw)) {
        return false;
    }
    std::string cleaned = trim(raw);
    if (cleaned.empty()) {
        return false;
    }
    std::istringstream iss(cleaned);
    char extra = '\0';
    if (!(iss >> outValue) || (iss >> extra)) {
        return false;
    }
    return true;
}

bool CommandParser::askYesNo(std::istream& in, std::ostream& out, const std::string& prompt) {
    out << prompt;
    std::string answer;
    if (!readLine(in, answer)) {
        return false;
    }
    answer = trim(answer);
    if (answer.empty()) {
        return false;
    }
    char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(answer[0])));
    return ch == 'y';
}

void CommandParser::printMenu(std::ostream& out) {
    out << "\n                      === MINI TEXT EDITOR ===\n"
        << "-------------------------------------------------------------------------\n"
        << "   1. Add/Insert Line   2. Edit Line          3. Delete Line\n"
        << "   4. Undo              5. Redo               6. Autocomplete\n"
        << "   7. Find & Replace    8. Word Count         9. Sort Lines\n"
        << "  10. Save/Load         0. Exit\n"
        << "-------------------------------------------------------------------------\n";
}

void CommandParser::run(std::istream& in, std::ostream& out) {
    while (true) {
        if (editor_.lineCount() > 0) {
            editor_.display(out);
        }
        printMenu(out);
        out << "Enter choice: ";

        int choice = -1;
        if (!readInt(in, choice)) {
            if (in.eof()) {
                break;
            }
            out << "Invalid input. Please enter a number from 0 to 10.\n";
            continue;
        }

        if (!handleChoice(choice, in, out)) {
            break;
        }
    }
}

bool CommandParser::handleChoice(int choice, std::istream& in, std::ostream& out) {
    switch (choice) {
        case 1:
            handleAddOrInsert(in, out);
            return true;
        case 2:
            handleEdit(in, out);
            return true;
        case 3:
            handleDelete(in, out);
            return true;
        case 4:
            handleUndo(out);
            return true;
        case 5:
            handleRedo(out);
            return true;
        case 6:
            handleAutocomplete(in, out);
            return true;
        case 7:
            handleFindAndReplace(in, out);
            return true;
        case 8:
            handleWordCount(in, out);
            return true;
        case 9:
            handleSortLines(in, out);
            return true;
        case 10:
            handleSaveOrLoad(in, out);
            return true;
        case 0:
            out << "Goodbye!\n";
            return false;
        default:
            out << "Invalid choice. Please enter a number from 0 to 10.\n";
            return true;
    }
}

void CommandParser::handleAddOrInsert(std::istream& in, std::ostream& out) {
    if (editor_.lineCount() == 0) {
        out << "Enter text for line 1: ";
        std::string text;
        if (readLine(in, text)) {
            editor_.addLine(text);
            out << "Added line 1.\n";
        }
        return;
    }

    out << "1. Add line at end\n"
        << "2. Insert line at specific position\n"
        << "Select option (1 or 2): ";
    int mode = 0;
    if (!readInt(in, mode) || (mode != 1 && mode != 2)) {
        out << "Invalid option.\n";
        return;
    }

    if (mode == 1) {
        out << "Enter text: ";
        std::string text;
        if (readLine(in, text)) {
            editor_.addLine(text);
            out << "Added line " << editor_.lineCount() << ".\n";
        }
        return;
    }

    out << "Enter line number (1 to " << (editor_.lineCount() + 1) << "): ";
    int lineNum = 0;
    if (!readInt(in, lineNum)) {
        out << "Invalid line number.\n";
        return;
    }

    out << "Enter text: ";
    std::string text;
    if (!readLine(in, text)) {
        return;
    }

    if (editor_.insertLine(lineNum, text)) {
        out << "Inserted at line " << lineNum << ".\n";
    } else {
        out << "Invalid line number. Valid range: 1 to " << (editor_.lineCount() + 1) << ".\n";
    }
}

void CommandParser::handleEdit(std::istream& in, std::ostream& out) {
    if (editor_.lineCount() == 0) {
        out << "Document is empty. Add a line first.\n";
        return;
    }

    out << "Enter line number to edit (1 to " << editor_.lineCount() << "): ";
    int lineNum = 0;
    if (!readInt(in, lineNum)) {
        out << "Invalid line number.\n";
        return;
    }

    if (lineNum < 1 || lineNum > editor_.lineCount()) {
        out << "Line " << lineNum << " does not exist.\n";
        return;
    }

    out << "Current text: " << editor_.getLineText(lineNum) << "\n";
    out << "Enter new text: ";
    std::string newText;
    if (!readLine(in, newText)) {
        return;
    }

    if (editor_.editLine(lineNum, newText)) {
        out << "Updated line " << lineNum << ".\n";
    }
}

void CommandParser::handleDelete(std::istream& in, std::ostream& out) {
    if (editor_.lineCount() == 0) {
        out << "Document is empty. Nothing to delete.\n";
        return;
    }

    out << "Enter line number to delete (1 to " << editor_.lineCount() << "): ";
    int lineNum = 0;
    if (!readInt(in, lineNum)) {
        out << "Invalid line number.\n";
        return;
    }

    if (editor_.deleteLine(lineNum)) {
        out << "Deleted line " << lineNum << ".\n";
    } else {
        out << "Line " << lineNum << " does not exist.\n";
    }
}

void CommandParser::handleUndo(std::ostream& out) {
    std::string message;
    editor_.undo(message);
    out << message << "\n";
}

void CommandParser::handleRedo(std::ostream& out) {
    std::string message;
    editor_.redo(message);
    out << message << "\n";
}

void CommandParser::handleAutocomplete(std::istream& in, std::ostream& out) {
    out << "Enter prefix to autocomplete: ";
    std::string prefix;
    if (!readLine(in, prefix)) {
        return;
    }
    prefix = trim(prefix);
    if (prefix.empty()) {
        out << "Prefix cannot be empty.\n";
        return;
    }

    std::vector<std::string> suggestions = editor_.suggest(prefix);
    if (suggestions.empty()) {
        out << "No suggestions found for '" << prefix << "'.\n";
        return;
    }

    out << "Suggestions for '" << prefix << "':";
    for (const std::string& word : suggestions) {
        out << "  " << word;
    }
    out << "\n";
}

void CommandParser::handleFindAndReplace(std::istream& in, std::ostream& out) {
    if (editor_.lineCount() == 0) {
        out << "Document is empty.\n";
        return;
    }

    out << "1. Find text\n"
        << "2. Find and Replace\n"
        << "Select option (1 or 2): ";
    int mode = 0;
    if (!readInt(in, mode) || (mode != 1 && mode != 2)) {
        out << "Invalid option.\n";
        return;
    }

    out << "Enter text to find: ";
    std::string target;
    if (!readLine(in, target) || target.empty()) {
        out << "Search text cannot be empty.\n";
        return;
    }

    const bool caseInsensitive = askYesNo(in, out, "Case-insensitive? (y/n): ");

    if (mode == 1) {
        std::vector<FindMatch> matches = editor_.find(target, caseInsensitive);
        if (matches.empty()) {
            out << "No matches found for '" << target << "'.\n";
        } else {
            for (const FindMatch& m : matches) {
                out << "  Found at line " << m.lineNumber
                    << " (col " << m.column << "): " << m.lineText << "\n";
            }
        }
        return;
    }

    out << "Enter replacement text: ";
    std::string replacement;
    if (!readLine(in, replacement)) {
        return;
    }

    const int count = editor_.replace(target, replacement, caseInsensitive);
    out << "Replaced " << count << " occurrence(s).\n";
}

void CommandParser::handleWordCount(std::istream& in, std::ostream& out) {
    DocumentStats stats = editor_.getStats();
    out << "Lines: " << stats.lineCount
        << " | Words: " << stats.wordCount
        << " | Characters: " << stats.charCount << "\n";

    if (stats.lineCount > 0 && askYesNo(in, out, "Jump to a specific line? (y/n): ")) {
        out << "Enter line number (1 to " << stats.lineCount << "): ";
        int lineNum = 0;
        if (readInt(in, lineNum) && editor_.goToLine(lineNum)) {
            out << "Moved cursor to line " << lineNum << ": " << editor_.getLineText(lineNum) << "\n";
        } else {
            out << "Invalid line number.\n";
        }
    }
}

void CommandParser::handleSortLines(std::istream& in, std::ostream& out) {
    if (editor_.lineCount() < 2) {
        out << "Need at least 2 lines to sort.\n";
        return;
    }

    out << "1. Ascending (A-Z)\n"
        << "2. Descending (Z-A)\n"
        << "Select sort order (1 or 2): ";
    int order = 0;
    if (!readInt(in, order) || (order != 1 && order != 2)) {
        out << "Invalid option.\n";
        return;
    }

    const bool ascending = (order == 1);
    editor_.sortLines(ascending);
    out << "Lines sorted " << (ascending ? "(A-Z)" : "(Z-A)") << ".\n";
}

void CommandParser::handleSaveOrLoad(std::istream& in, std::ostream& out) {
    out << "1. Save to file\n"
        << "2. Load from file\n"
        << "Select option (1 or 2): ";
    int mode = 0;
    if (!readInt(in, mode) || (mode != 1 && mode != 2)) {
        out << "Invalid option.\n";
        return;
    }

    out << "Enter filename: ";
    std::string filename;
    if (!readLine(in, filename)) {
        return;
    }
    filename = trim(filename);
    if (filename.empty()) {
        out << "Filename cannot be empty.\n";
        return;
    }

    if (mode == 1) {
        if (editor_.saveToFile(filename)) {
            out << "Saved document to '" << filename << "'.\n";
        } else {
            out << "Failed to save to '" << filename << "'.\n";
        }
    } else {
        if (editor_.loadFromFile(filename)) {
            out << "Loaded document from '" << filename << "'.\n";
        } else {
            out << "Failed to load '" << filename << "'.\n";
        }
    }
}
