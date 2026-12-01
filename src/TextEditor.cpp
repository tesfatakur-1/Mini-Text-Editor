#include "TextEditor.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>

TextEditor::TextEditor() {
    autocompleteTrie_.loadDefaultWords();
}

std::string TextEditor::toLower(const std::string& input) {
    std::string result;
    result.reserve(input.size());
    for (unsigned char ch : input) {
        result.push_back(static_cast<char>(std::tolower(ch)));
    }
    return result;
}

int TextEditor::countWordsInLine(const std::string& line) {
    std::istringstream iss(line);
    std::string word;
    int count = 0;
    while (iss >> word) {
        ++count;
    }
    return count;
}

void TextEditor::rebuildTrie() {
    autocompleteTrie_.clear();
    autocompleteTrie_.loadDefaultWords();

    LineNode* current = lines_.getHead();
    while (current != nullptr) {
        autocompleteTrie_.insertText(current->text);
        current = current->next;
    }
}

void TextEditor::addLine(const std::string& text) {
    lines_.appendLine(text);
    undoStack_.push(EditAction(ActionType::ADD_LINE, lines_.size(), "", text));
    redoStack_.clear();
    autocompleteTrie_.insertText(text);
}

bool TextEditor::insertLine(int lineNumber, const std::string& text) {
    if (!lines_.insertLine(lineNumber, text)) {
        return false;
    }

    undoStack_.push(EditAction(ActionType::INSERT_LINE, lineNumber, "", text));
    redoStack_.clear();
    autocompleteTrie_.insertText(text);
    return true;
}

bool TextEditor::editLine(int lineNumber, const std::string& newText) {
    std::string oldText;
    if (!lines_.editLine(lineNumber, newText, oldText)) {
        return false;
    }

    undoStack_.push(EditAction(ActionType::EDIT_LINE, lineNumber, oldText, newText));
    redoStack_.clear();
    rebuildTrie();
    return true;
}

bool TextEditor::deleteLine(int lineNumber) {
    std::string deletedText;
    if (!lines_.deleteLine(lineNumber, deletedText)) {
        return false;
    }

    undoStack_.push(EditAction(ActionType::DELETE_LINE, lineNumber, deletedText, ""));
    redoStack_.clear();
    rebuildTrie();
    return true;
}

bool TextEditor::undo(std::string& messageOut) {
    EditAction action;
    if (!undoStack_.pop(action)) {
        messageOut = "Nothing to undo.";
        return false;
    }

    std::string discarded;
    switch (action.type) {
        case ActionType::ADD_LINE:
            lines_.deleteLine(action.lineNumber, discarded);
            messageOut = "Undid adding line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::INSERT_LINE:
            lines_.deleteLine(action.lineNumber, discarded);
            messageOut = "Undid inserting line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::EDIT_LINE:
            lines_.editLine(action.lineNumber, action.oldText, discarded);
            messageOut = "Undid editing line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::DELETE_LINE:
            lines_.insertLine(action.lineNumber, action.oldText);
            messageOut = "Undid deleting line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::REPLACE_ALL:
            for (const LineChange& change : action.batchChanges) {
                lines_.editLine(change.lineNumber, change.oldText, discarded);
            }
            messageOut = "Undid replace across " + std::to_string(action.batchChanges.size()) + " line(s).";
            break;

        case ActionType::SORT_LINES:
            for (const LineChange& change : action.batchChanges) {
                lines_.editLine(change.lineNumber, change.oldText, discarded);
            }
            messageOut = "Undid sorting lines.";
            break;
    }

    redoStack_.push(action);
    rebuildTrie();
    return true;
}

bool TextEditor::redo(std::string& messageOut) {
    EditAction action;
    if (!redoStack_.pop(action)) {
        messageOut = "Nothing to redo.";
        return false;
    }

    std::string discarded;
    switch (action.type) {
        case ActionType::ADD_LINE:
            lines_.insertLine(action.lineNumber, action.newText);
            messageOut = "Redid adding line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::INSERT_LINE:
            lines_.insertLine(action.lineNumber, action.newText);
            messageOut = "Redid inserting line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::EDIT_LINE:
            lines_.editLine(action.lineNumber, action.newText, discarded);
            messageOut = "Redid editing line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::DELETE_LINE:
            lines_.deleteLine(action.lineNumber, discarded);
            messageOut = "Redid deleting line " + std::to_string(action.lineNumber) + ".";
            break;

        case ActionType::REPLACE_ALL:
            for (const LineChange& change : action.batchChanges) {
                lines_.editLine(change.lineNumber, change.newText, discarded);
            }
            messageOut = "Redid replace across " + std::to_string(action.batchChanges.size()) + " line(s).";
            break;

        case ActionType::SORT_LINES:
            for (const LineChange& change : action.batchChanges) {
                lines_.editLine(change.lineNumber, change.newText, discarded);
            }
            messageOut = "Redid sorting lines.";
            break;
    }

    undoStack_.push(action);
    rebuildTrie();
    return true;
}

std::vector<std::string> TextEditor::suggest(const std::string& prefix, int maxSuggestions) const {
    return autocompleteTrie_.suggest(prefix, maxSuggestions);
}

std::vector<FindMatch> TextEditor::find(const std::string& query, bool caseInsensitive) const {
    std::vector<FindMatch> matches;
    if (query.empty()) {
        return matches;
    }

    const std::string needle = caseInsensitive ? toLower(query) : query;
    int lineNum = 1;
    LineNode* current = lines_.getHead();

    while (current != nullptr) {
        const std::string haystack = caseInsensitive ? toLower(current->text) : current->text;
        std::size_t pos = haystack.find(needle);
        if (pos != std::string::npos) {
            matches.push_back(FindMatch{lineNum, pos + 1, current->text});
        }
        current = current->next;
        ++lineNum;
    }

    return matches;
}

int TextEditor::replace(const std::string& target, const std::string& replacement, bool caseInsensitive) {
    if (target.empty()) {
        return 0;
    }

    const std::string needle = caseInsensitive ? toLower(target) : target;
    EditAction batchAction;
    batchAction.type = ActionType::REPLACE_ALL;

    int totalReplacements = 0;
    int lineNum = 1;
    LineNode* current = lines_.getHead();

    while (current != nullptr) {
        const std::string& original = current->text;
        const std::string searchable = caseInsensitive ? toLower(original) : original;

        std::size_t searchPos = 0;
        std::size_t foundPos = searchable.find(needle, searchPos);

        if (foundPos != std::string::npos) {
            std::string updated;
            updated.reserve(original.size());

            while (foundPos != std::string::npos) {
                updated.append(original, searchPos, foundPos - searchPos);
                updated.append(replacement);
                ++totalReplacements;

                searchPos = foundPos + needle.size();
                foundPos = searchable.find(needle, searchPos);
            }
            updated.append(original, searchPos, original.size() - searchPos);

            batchAction.batchChanges.push_back(LineChange{lineNum, original, updated});
            current->text = updated;
        }

        current = current->next;
        ++lineNum;
    }

    if (totalReplacements > 0) {
        undoStack_.push(batchAction);
        redoStack_.clear();
        rebuildTrie();
    }

    return totalReplacements;
}

bool TextEditor::sortLines(bool ascending) {
    if (lines_.size() < 2) {
        return false;
    }

    std::vector<std::string> beforeOrder;
    beforeOrder.reserve(static_cast<std::size_t>(lines_.size()));
    for (LineNode* cur = lines_.getHead(); cur != nullptr; cur = cur->next) {
        beforeOrder.push_back(cur->text);
    }

    lines_.sortLines(ascending);

    EditAction sortAction;
    sortAction.type = ActionType::SORT_LINES;
    bool changed = false;
    int lineNum = 1;
    for (LineNode* cur = lines_.getHead(); cur != nullptr; cur = cur->next, ++lineNum) {
        const std::string& oldText = beforeOrder[static_cast<std::size_t>(lineNum - 1)];
        if (oldText != cur->text) {
            changed = true;
        }
        sortAction.batchChanges.push_back(LineChange{lineNum, oldText, cur->text});
    }

    if (changed) {
        undoStack_.push(sortAction);
        redoStack_.clear();
    }
    return true;
}

DocumentStats TextEditor::getStats() const {
    DocumentStats stats{0, 0, 0};
    LineNode* current = lines_.getHead();
    while (current != nullptr) {
        ++stats.lineCount;
        stats.wordCount += countWordsInLine(current->text);
        stats.charCount += static_cast<int>(current->text.size());
        current = current->next;
    }
    return stats;
}

bool TextEditor::goToLine(int lineNumber) {
    return lines_.goToLine(lineNumber);
}

bool TextEditor::moveUp() {
    return lines_.moveUp();
}

bool TextEditor::moveDown() {
    return lines_.moveDown();
}

bool TextEditor::saveToFile(const std::string& filename) const {
    std::ofstream outFile(filename);
    if (!outFile.is_open()) {
        return false;
    }

    LineNode* current = lines_.getHead();
    while (current != nullptr) {
        outFile << current->text << '\n';
        current = current->next;
    }

    return outFile.good();
}

bool TextEditor::loadFromFile(const std::string& filename) {
    std::ifstream inFile(filename);
    if (!inFile.is_open()) {
        return false;
    }

    lines_.clear();
    undoStack_.clear();
    redoStack_.clear();

    std::string line;
    while (std::getline(inFile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines_.appendLine(line);
    }

    if (!lines_.empty()) {
        lines_.goToLine(1);
    }
    rebuildTrie();
    return true;
}

void TextEditor::clearDocument() {
    lines_.clear();
    undoStack_.clear();
    redoStack_.clear();
    rebuildTrie();
}

int TextEditor::lineCount() const {
    return lines_.size();
}

int TextEditor::cursorLine() const {
    return lines_.getCursorLine();
}

std::string TextEditor::getLineText(int lineNumber) const {
    LineNode* node = lines_.getNodeAt(lineNumber);
    return (node != nullptr) ? node->text : "";
}

void TextEditor::display(std::ostream& os) const {
    os << "\n--- Current Document (" << lines_.size() << " line(s)) ---\n";
    if (lines_.empty()) {
        os << "  (empty document)\n";
        return;
    }

    int lineNum = 1;
    LineNode* current = lines_.getHead();
    const int activeLine = lines_.getCursorLine();

    while (current != nullptr) {
        const char marker = (lineNum == activeLine) ? '>' : ' ';
        os << marker << std::setw(2) << lineNum << " | " << current->text << '\n';
        current = current->next;
        ++lineNum;
    }
}
