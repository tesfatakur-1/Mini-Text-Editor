#ifndef TEXT_EDITOR_H
#define TEXT_EDITOR_H

#include "DoublyLinkedList.h"
#include "Trie.h"
#include "UndoRedoStack.h"

#include <ostream>
#include <string>
#include <vector>

struct FindMatch {
    int lineNumber;
    std::size_t column;
    std::string lineText;
};

struct DocumentStats {
    int lineCount;
    int wordCount;
    int charCount;
};

class TextEditor {
public:
    TextEditor();

    void addLine(const std::string& text);
    bool insertLine(int lineNumber, const std::string& text);
    bool editLine(int lineNumber, const std::string& newText);
    bool deleteLine(int lineNumber);

    bool undo(std::string& messageOut);
    bool redo(std::string& messageOut);

    std::vector<std::string> suggest(const std::string& prefix, int maxSuggestions = 15) const;
    std::vector<FindMatch> find(const std::string& query, bool caseInsensitive) const;
    int replace(const std::string& target, const std::string& replacement, bool caseInsensitive);
    bool sortLines(bool ascending = true);

    DocumentStats getStats() const;

    bool goToLine(int lineNumber);
    bool moveUp();
    bool moveDown();

    bool saveToFile(const std::string& filename) const;
    bool loadFromFile(const std::string& filename);
    void clearDocument();

    int lineCount() const;
    int cursorLine() const;
    std::string getLineText(int lineNumber) const;

    void display(std::ostream& os) const;

private:
    DoublyLinkedList lines_;
    ActionStack undoStack_;
    ActionStack redoStack_;
    Trie autocompleteTrie_;

    void rebuildTrie();
    static std::string toLower(const std::string& input);
    static int countWordsInLine(const std::string& line);
};

#endif // TEXT_EDITOR_H
