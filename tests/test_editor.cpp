#include "CommandParser.h"
#include "DoublyLinkedList.h"
#include "TextEditor.h"
#include "Trie.h"
#include "UndoRedoStack.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

void testDoublyLinkedList() {
    DoublyLinkedList list;
    assert(list.empty());
    assert(list.size() == 0);

    list.appendLine("Hello");
    list.appendLine("Data");
    assert(list.size() == 2);
    assert(list.getCursorLine() == 2);

    assert(list.insertLine(2, "World"));
    assert(list.size() == 3);
    assert(list.getNodeAt(1)->text == "Hello");
    assert(list.getNodeAt(2)->text == "World");
    assert(list.getNodeAt(3)->text == "Data");

    std::string oldText;
    assert(list.editLine(2, "DSA", oldText));
    assert(oldText == "World");
    assert(list.getNodeAt(2)->text == "DSA");

    assert(list.goToLine(1));
    assert(list.getCursorLine() == 1);
    assert(!list.moveUp());
    assert(list.moveDown());
    assert(list.getCursorLine() == 2);

    std::string deletedText;
    assert(list.deleteLine(2, deletedText));
    assert(deletedText == "DSA");
    assert(list.size() == 2);
    assert(list.getNodeAt(2)->text == "Data");
}

void testActionStack() {
    ActionStack stack;
    assert(stack.empty());

    stack.push(EditAction(ActionType::ADD_LINE, 1, "", "Line 1"));
    stack.push(EditAction(ActionType::EDIT_LINE, 1, "Line 1", "Line One"));
    assert(stack.size() == 2);

    EditAction top;
    assert(stack.peek(top));
    assert(top.type == ActionType::EDIT_LINE);
    assert(top.newText == "Line One");

    EditAction popped;
    assert(stack.pop(popped));
    assert(popped.type == ActionType::EDIT_LINE);
    assert(stack.pop(popped));
    assert(popped.type == ActionType::ADD_LINE);
    assert(stack.empty());
    assert(!stack.pop(popped));
}

void testTrie() {
    Trie trie;
    trie.loadDefaultWords();
    trie.insert("prototype");

    assert(trie.search("Program"));
    assert(trie.search("prototype"));
    assert(!trie.search("nonexistentword"));

    std::vector<std::string> results = trie.suggest("pro");
    bool hasProgram = false;
    bool hasProject = false;
    bool hasProcess = false;
    bool hasPrototype = false;
    for (const std::string& w : results) {
        if (w == "program") hasProgram = true;
        if (w == "project") hasProject = true;
        if (w == "process") hasProcess = true;
        if (w == "prototype") hasPrototype = true;
    }
    assert(hasProgram && hasProject && hasProcess && hasPrototype);
}

void testTextEditorWorkflow() {
    TextEditor editor;
    editor.addLine("Data structures are fun");
    editor.addLine("This is our proj");
    assert(editor.lineCount() == 2);

    std::vector<FindMatch> exactMatches = editor.find("data", false);
    assert(exactMatches.empty());

    std::vector<FindMatch> insensitiveMatches = editor.find("data", true);
    assert(insensitiveMatches.size() == 1);
    assert(insensitiveMatches[0].lineNumber == 1);

    int replaced = editor.replace("proj", "project", false);
    assert(replaced == 1);
    assert(editor.getLineText(2) == "This is our project");

    std::string msg;
    assert(editor.undo(msg));
    assert(editor.getLineText(2) == "This is our proj");

    assert(editor.redo(msg));
    assert(editor.getLineText(2) == "This is our project");

    // New edit clears redo stack.
    editor.addLine("Third line");
    assert(!editor.redo(msg));

    DocumentStats stats = editor.getStats();
    assert(stats.lineCount == 3);
    assert(stats.wordCount == 10);

    const std::string tempFile = "test_temp_doc.txt";
    assert(editor.saveToFile(tempFile));

    TextEditor reloaded;
    assert(reloaded.loadFromFile(tempFile));
    assert(reloaded.lineCount() == 3);
    assert(reloaded.getLineText(1) == "Data structures are fun");
    assert(reloaded.getLineText(2) == "This is our project");
    assert(reloaded.getLineText(3) == "Third line");

    std::remove(tempFile.c_str());

    // Test sorting lines and undoing/redoing the sort.
    TextEditor sortEditor;
    sortEditor.addLine("Zebra");
    sortEditor.addLine("apple");
    sortEditor.addLine("Mango");
    assert(sortEditor.sortLines(true));
    assert(sortEditor.getLineText(1) == "apple");
    assert(sortEditor.getLineText(2) == "Mango");
    assert(sortEditor.getLineText(3) == "Zebra");

    assert(sortEditor.undo(msg));
    assert(sortEditor.getLineText(1) == "Zebra");
    assert(sortEditor.getLineText(2) == "apple");
    assert(sortEditor.getLineText(3) == "Mango");

    assert(sortEditor.redo(msg));
    assert(sortEditor.getLineText(1) == "apple");
    assert(sortEditor.getLineText(2) == "Mango");
    assert(sortEditor.getLineText(3) == "Zebra");
}

void testCommandParser() {
    std::ostringstream menuOut;
    CommandParser::printMenu(menuOut);
    const std::string menuStr = menuOut.str();
    const std::size_t firstExit = menuStr.find("0. Exit");
    assert(firstExit != std::string::npos);
    assert(menuStr.find("0. Exit", firstExit + 1) == std::string::npos);

    TextEditor editor;
    CommandParser parser(editor);
    std::istringstream in("1\nHello world\n8\nn\n0\n");
    std::ostringstream out;

    parser.run(in, out);
    assert(editor.lineCount() == 1);
    assert(editor.getLineText(1) == "Hello world");
    assert(out.str().find("Words: 2") != std::string::npos);
    assert(out.str().find("Goodbye!") != std::string::npos);
}

} // namespace

int main() {
    testDoublyLinkedList();
    testActionStack();
    testTrie();
    testTextEditorWorkflow();
    testCommandParser();

    std::cout << "All Mini Text Editor tests passed!" << std::endl;
    return 0;
}
