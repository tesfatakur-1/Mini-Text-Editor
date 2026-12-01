#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include "TextEditor.h"

#include <istream>
#include <ostream>
#include <string>

class CommandParser {
public:
    explicit CommandParser(TextEditor& editor);

    void run(std::istream& in, std::ostream& out);
    bool handleChoice(int choice, std::istream& in, std::ostream& out);

    static void printMenu(std::ostream& out);

private:
    TextEditor& editor_;

    void handleAddOrInsert(std::istream& in, std::ostream& out);
    void handleEdit(std::istream& in, std::ostream& out);
    void handleDelete(std::istream& in, std::ostream& out);
    void handleUndo(std::ostream& out);
    void handleRedo(std::ostream& out);
    void handleAutocomplete(std::istream& in, std::ostream& out);
    void handleFindAndReplace(std::istream& in, std::ostream& out);
    void handleWordCount(std::istream& in, std::ostream& out);
    void handleSortLines(std::istream& in, std::ostream& out);
    void handleSaveOrLoad(std::istream& in, std::ostream& out);

    static std::string trim(const std::string& str);
    static bool readLine(std::istream& in, std::string& outLine);
    static bool readInt(std::istream& in, int& outValue);
    static bool askYesNo(std::istream& in, std::ostream& out, const std::string& prompt);
};

#endif // COMMAND_PARSER_H
