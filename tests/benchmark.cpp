// Tests for the Mini Text Editor (they use our real code, nothing is copied).
//
// Build and run from the project folder (PowerShell):
//   g++ -std=c++17 -Isrc tests\test_editor.cpp (Get-ChildItem src\*.cpp | Where-Object { $_.Name -ne 'main.cpp' }).FullName -o test_editor.exe
//   .\test_editor.exe
//
// Note: main.cpp is NOT compiled here, because this file has its own main().

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>

#include "LineList.h"
#include "stack.h"
#include "action.h"
#include "history.h"
#include "Trie.h"
#include "addLine.h"
#include "editLine.h"
#include "deleteLine.h"
#include "sortLines.h"
#include "wordCount.h"
#include "Autocomplete.h"
#include "FindReplace.h"
#include "saveLoad.h"
using namespace std;

// ============================ tiny test helpers ============================

static int passed = 0;
static int failed = 0;

static void check(bool ok, string text, int line) {
    if (ok) {
        passed++;
    } else {
        failed++;
        cout << "  FAIL (line " << line << "): " << text << endl;
    }
}
#define CHECK(condition) check((condition), #condition, __LINE__)

// Runs one feature of the editor with FAKE keyboard input.
// Returns everything the feature printed, so we can check it.
static string runWithInput(void (*feature)(), string input) {
    istringstream fakeKeyboard(input);
    ostringstream fakeScreen;
    streambuf* oldIn = cin.rdbuf(fakeKeyboard.rdbuf());
    streambuf* oldOut = cout.rdbuf(fakeScreen.rdbuf());

    feature();

    cout.rdbuf(oldOut);
    cin.rdbuf(oldIn);
    cin.clear();
    return fakeScreen.str();
}

static bool contains(string text, string part) {
    return text.find(part) != string::npos;
}

static void resetEditor() {
    lines.clear();
    clearHistory();
}

// put the document in a known state: "a\nb\nc" = three lines a, b, c
static void setDocument(string text) {
    resetEditor();
    lines.setAllText(text);
}

static void writeFile(string name, string content) {
    ofstream out(name.c_str());
    out << content;
}

static string readFile(string name) {
    ifstream in(name.c_str());
    stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

// check that every node's prev/next links agree with each other
static bool linksAreOk() {
    int counted = 0;
    Node* previous = NULL;
    Node* current = lines.getHead();
    while (current != NULL) {
        if (current->prev != previous) {
            return false;
        }
        previous = current;
        current = current->next;
        counted++;
    }
    return counted == lines.size();
}

// do a change AND save it in the history (like the real features do)
static void doInsert(int pos, string text) {
    lines.insertAt(pos, text);
    recordAction(INSERT_LINE, pos, "", text, newGroupId());
}
static void doEdit(int pos, string text) {
    string old = lines.getAt(pos);
    lines.editAt(pos, text);
    recordAction(EDIT_LINE, pos, old, text, newGroupId());
}
static void doDelete(int pos) {
    string old = lines.getAt(pos);
    lines.deleteAt(pos);
    recordAction(DELETE_LINE, pos, old, "", newGroupId());
}
static void doSort(int mode) {
    string before = lines.allText();
    lines.sort(mode);
    recordAction(SORT_LINES, 0, before, lines.allText(), newGroupId());
}
static string doUndo() { return runWithInput(undo, ""); }
static string doRedo() { return runWithInput(redo, ""); }

// ============================ 1. doubly linked list ============================

static void testLineList() {
    cout << "Doubly linked list..." << endl;
    resetEditor();
    CHECK(lines.size() == 0);
    CHECK(lines.getHead() == NULL);

    lines.addAtEnd("Hello");
    lines.addAtEnd("Data");
    CHECK(lines.size() == 2);

    // insert in the middle, at the start and at the end
    CHECK(lines.insertAt(2, "World"));
    CHECK(lines.allText() == "Hello\nWorld\nData");
    CHECK(lines.insertAt(1, "First"));
    CHECK(lines.insertAt(lines.size() + 1, "Last"));
    CHECK(lines.allText() == "First\nHello\nWorld\nData\nLast");
    CHECK(linksAreOk());

    // wrong positions are refused and change nothing
    CHECK(!lines.insertAt(0, "x"));
    CHECK(!lines.insertAt(99, "x"));
    CHECK(lines.size() == 5);

    // edit
    CHECK(lines.editAt(3, "DSA"));
    CHECK(lines.getAt(3) == "DSA");
    CHECK(!lines.editAt(9, "x"));
    CHECK(lines.getAt(9) == "");
    CHECK(lines.getAt(0) == "");

    // delete: middle, first, last
    CHECK(lines.deleteAt(3));
    CHECK(lines.allText() == "First\nHello\nData\nLast");
    CHECK(lines.deleteAt(1));
    CHECK(lines.allText() == "Hello\nData\nLast");
    CHECK(lines.deleteAt(lines.size()));
    CHECK(lines.allText() == "Hello\nData");
    CHECK(linksAreOk());
    CHECK(!lines.deleteAt(0));
    CHECK(!lines.deleteAt(5));

    // delete everything, then the list must still work
    CHECK(lines.deleteAt(1));
    CHECK(lines.deleteAt(1));
    CHECK(lines.size() == 0);
    CHECK(lines.getHead() == NULL);
    lines.addAtEnd("again");
    CHECK(lines.allText() == "again");
    CHECK(linksAreOk());

    // counting
    lines.setAllText("one two\nthree");
    CHECK(lines.totalWords() == 3);
    CHECK(lines.totalChars() == 12);
    lines.setAllText("  spaced    out  \n\nend");
    CHECK(lines.totalWords() == 3);

    // whole document as text (used by undo of sort / load)
    lines.setAllText("a\n\nb");
    CHECK(lines.size() == 3);
    CHECK(lines.getAt(2) == "");
    CHECK(lines.allText() == "a\n\nb");
    lines.clear();
    CHECK(lines.size() == 0);
}

// ============================ 2. insertion sort ============================

static void testSorting() {
    cout << "Insertion sort..." << endl;

    lines.setAllText("Zebra\napple\nMango");
    lines.sort(1);                                   // A to Z, capitals ignored
    CHECK(lines.allText() == "apple\nMango\nZebra");
    lines.sort(2);                                   // Z to A
    CHECK(lines.allText() == "Zebra\nMango\napple");

    lines.setAllText("ccc\na\nbb");
    lines.sort(3);                                   // shortest first
    CHECK(lines.allText() == "a\nbb\nccc");
    lines.sort(4);                                   // longest first
    CHECK(lines.allText() == "ccc\nbb\na");

    lines.setAllText("bb\naa\ncc");                  // same length: order must not change (stable)
    lines.sort(3);
    CHECK(lines.allText() == "bb\naa\ncc");

    lines.setAllText("apple\napricot\nApple");       // same first letter: next letters decide
    lines.sort(1);
    CHECK(lines.getAt(3) == "apricot");
    CHECK(linksAreOk());

    // nothing to sort must not crash
    lines.clear();
    lines.sort(1);
    CHECK(lines.size() == 0);
    lines.setAllText("only");
    lines.sort(1);
    CHECK(lines.allText() == "only");
}

// ============================ 3. stack ============================

static Action makeAction(ActionType type, int lineNo, string oldText, string newText, int group) {
    Action a;
    a.type = type;
    a.lineNo = lineNo;
    a.oldText = oldText;
    a.newText = newText;
    a.groupId = group;
    return a;
}

static void testStack() {
    cout << "Stack..." << endl;
    Stack s;
    CHECK(s.isEmpty());
    CHECK(s.size() == 0);

    s.push(makeAction(INSERT_LINE, 1, "", "one", 1));
    s.push(makeAction(EDIT_LINE, 2, "old", "new", 2));
    s.push(makeAction(DELETE_LINE, 3, "gone", "", 3));
    CHECK(!s.isEmpty());
    CHECK(s.size() == 3);

    // last in, first out
    CHECK(s.top().lineNo == 3);
    CHECK(s.top().type == DELETE_LINE);
    CHECK(s.size() == 3);                            // top() does not remove

    Action a = s.pop();
    CHECK(a.lineNo == 3);
    CHECK(a.oldText == "gone");
    a = s.pop();
    CHECK(a.type == EDIT_LINE);
    CHECK(a.newText == "new");
    a = s.pop();
    CHECK(a.type == INSERT_LINE);
    CHECK(s.isEmpty());

    // popping an empty stack must not crash
    a = s.pop();
    CHECK(s.size() == 0);

    s.push(makeAction(INSERT_LINE, 1, "", "x", 1));
    s.push(makeAction(INSERT_LINE, 2, "", "y", 2));
    s.clear();
    CHECK(s.isEmpty());
}

// ============================ 4. trie ============================

static void testTrie() {
    cout << "Trie..." << endl;
    Trie t;
    string r[10];

    t.insert("program");
    t.insert("project");
    t.insert("process");
    t.insert("Prototype");                            // capitals are stored as lower case
    t.insert("apple");
    t.insert("pro");

    int n = t.suggest("pro", r, 10);
    CHECK(n == 5);
    CHECK(r[0] == "pro");
    CHECK(r[1] == "process");                         // A to Z order
    CHECK(r[2] == "program");
    CHECK(r[3] == "project");
    CHECK(r[4] == "prototype");

    CHECK(t.suggest("PRO", r, 10) == 5);              // the prefix may use capitals
    CHECK(t.suggest("proj", r, 10) == 1);
    CHECK(r[0] == "project");
    CHECK(t.suggest("zzz", r, 10) == 0);              // no such word
    CHECK(t.suggest("gram", r, 10) == 0);             // only the BEGINNING of a word counts
    CHECK(t.suggest("pr0", r, 10) == 0);              // not a letter
    CHECK(t.suggest("pro", r, 2) == 2);               // maxResults is respected

    t.insert("it's");                                 // not only letters: ignored
    t.insert("abc123");
    CHECK(t.suggest("it", r, 10) == 0);
    CHECK(t.suggest("abc", r, 10) == 0);

    CHECK(t.suggest("", r, 3) == 3);                  // empty prefix = first words A to Z
    CHECK(r[0] == "apple");

    t.clear();
    CHECK(t.suggest("pro", r, 10) == 0);
    t.insert("again");
    CHECK(t.suggest("ag", r, 10) == 1);               // still works after clear()
}

// ============================ 5. history (undo / redo) ============================

static void testHistory() {
    cout << "Undo / redo..." << endl;

    // nothing to undo or redo
    resetEditor();
    CHECK(contains(doUndo(), "Nothing to undo"));
    CHECK(contains(doRedo(), "Nothing to redo"));

    // insert
    doInsert(1, "A");
    doInsert(2, "B");
    doUndo();
    CHECK(lines.allText() == "A");
    doRedo();
    CHECK(lines.allText() == "A\nB");

    // edit
    doEdit(2, "Bee");
    doUndo();
    CHECK(lines.allText() == "A\nB");
    doRedo();
    CHECK(lines.allText() == "A\nBee");

    // delete (first line)
    doDelete(1);
    CHECK(lines.allText() == "Bee");
    doUndo();
    CHECK(lines.allText() == "A\nBee");
    doRedo();
    CHECK(lines.allText() == "Bee");

    // undo everything step by step, then redo everything
    doUndo();                                         // undo delete
    doUndo();                                         // undo edit
    doUndo();                                         // undo insert B
    doUndo();                                         // undo insert A
    CHECK(lines.size() == 0);
    doRedo(); doRedo(); doRedo(); doRedo();
    CHECK(lines.allText() == "Bee");
    CHECK(linksAreOk());

    // sort
    setDocument("c\na\nb");
    doSort(1);
    CHECK(lines.allText() == "a\nb\nc");
    doUndo();
    CHECK(lines.allText() == "c\na\nb");
    doRedo();
    CHECK(lines.allText() == "a\nb\nc");

    // a group of changes is undone and redone together (like loading a file)
    resetEditor();
    int group = newGroupId();
    for (int i = 1; i <= 3; i++) {
        string text = "line";
        lines.addAtEnd(text);
        recordAction(INSERT_LINE, i, "", text, group);
    }
    string message = doUndo();
    CHECK(lines.size() == 0);
    CHECK(contains(message, "3 changes"));
    doRedo();
    CHECK(lines.size() == 3);

    // a NEW change clears the redo history
    resetEditor();
    doInsert(1, "A");
    doUndo();
    doInsert(1, "B");
    CHECK(contains(doRedo(), "Nothing to redo"));
    CHECK(lines.allText() == "B");

    // clearHistory() forgets everything
    doInsert(2, "C");
    clearHistory();
    CHECK(contains(doUndo(), "Nothing to undo"));
    CHECK(lines.allText() == "B\nC");
}

// ============================ 6. features (typed input) ============================

static void testAddLine() {
    cout << "Add / insert line..." << endl;

    // type two lines, then insert one at position 1
    resetEditor();
    runWithInput(addLine, "1\nhello\n1\nworld\n2\n1\nfirst\n0\n");
    CHECK(lines.allText() == "first\nhello\nworld");
    doUndo();                                         // undo the insert
    CHECK(lines.allText() == "hello\nworld");

    // cancel with /back and with 0, nothing changes
    resetEditor();
    runWithInput(addLine, "1\n/back\n2\n0\n0\n");
    CHECK(lines.size() == 0);

    // invalid position
    string out = runWithInput(addLine, "2\n9\n0\n");
    CHECK(contains(out, "Invalid line number"));
    CHECK(lines.size() == 0);

    // invalid menu option
    out = runWithInput(addLine, "7\nabc\n0\n");
    CHECK(contains(out, "Invalid option"));

    // from a file: start at file line 2, put the lines at position 1
    writeFile("test_tmp_add.txt", "a\nb\nc\n");
    setDocument("x");
    out = runWithInput(addLine, "3\ntest_tmp_add.txt\n2\n1\n0\n");
    CHECK(contains(out, "2 lines added"));
    CHECK(lines.allText() == "b\nc\nx");
    doUndo();                                         // ONE undo removes both lines
    CHECK(lines.allText() == "x");

    // whole file
    resetEditor();
    runWithInput(addLine, "3\ntest_tmp_add.txt\n1\n1\n0\n");
    CHECK(lines.allText() == "a\nb\nc");

    // start line after the end of the file
    setDocument("x");
    out = runWithInput(addLine, "3\ntest_tmp_add.txt\n9\n1\n0\n");
    CHECK(contains(out, "nothing was added"));
    CHECK(lines.allText() == "x");

    // missing file and empty file
    out = runWithInput(addLine, "3\nno_such_file.txt\n0\n");
    CHECK(contains(out, "Could not open"));
    writeFile("test_tmp_empty.txt", "");
    out = runWithInput(addLine, "3\ntest_tmp_empty.txt\n0\n");
    CHECK(contains(out, "EMPTY"));

    // Windows line endings and the UTF-8 mark are cleaned
    writeFile("test_tmp_win.txt", "\xEF\xBB\xBF" "first\r\nsecond\r\n");
    resetEditor();
    runWithInput(addLine, "3\ntest_tmp_win.txt\n1\n1\n0\n");
    CHECK(lines.allText() == "first\nsecond");

    remove("test_tmp_add.txt");
    remove("test_tmp_empty.txt");
    remove("test_tmp_win.txt");
}

static void testEditLine() {
    cout << "Edit line..." << endl;

    // empty document
    resetEditor();
    CHECK(contains(runWithInput(editLine, ""), "The document is empty"));

    // retype a whole line
    setDocument("hello\nworld");
    runWithInput(editLine, "1\n1\nHi there\n0\n");
    CHECK(lines.allText() == "Hi there\nworld");

    // replace a word
    runWithInput(editLine, "2\n2\nworld\nplanet\n0\n");
    CHECK(lines.allText() == "Hi there\nplanet");

    // word that is not in the line
    string out = runWithInput(editLine, "2\n1\nzebra\nx\n0\n");
    CHECK(contains(out, "was not found"));
    CHECK(lines.allText() == "Hi there\nplanet");

    // insert words before word 2
    runWithInput(editLine, "3\n1\n2\nbig\n0\n");
    CHECK(lines.allText() == "Hi big there\nplanet");

    // insert words at the end (word number = number of words + 1)
    runWithInput(editLine, "3\n2\n2\nX\n0\n");
    CHECK(lines.getAt(2) == "planet X");

    // undo goes back one edit at a time
    doUndo();
    CHECK(lines.getAt(2) == "planet");
    doUndo();
    CHECK(lines.getAt(1) == "Hi there");

    // invalid line number and cancelling
    out = runWithInput(editLine, "1\n9\n0\n");
    CHECK(contains(out, "Invalid line number"));
    runWithInput(editLine, "1\n1\n/back\n0\n");
    CHECK(lines.getAt(1) == "Hi there");
    runWithInput(editLine, "1\n0\n0\n");
    CHECK(lines.getAt(1) == "Hi there");
}

static void testDeleteLine() {
    cout << "Delete line..." << endl;

    // empty document
    resetEditor();
    CHECK(contains(runWithInput(deleteLine, ""), "The document is empty"));

    // delete a whole line, then undo it
    setDocument("one\ntwo\nthree");
    runWithInput(deleteLine, "1\n2\n0\n");
    CHECK(lines.allText() == "one\nthree");
    doUndo();
    CHECK(lines.allText() == "one\ntwo\nthree");

    // delete a word
    setDocument("hello big world");
    runWithInput(deleteLine, "2\n1\nbig\n0\n");
    CHECK(lines.allText() == "hello world");
    doUndo();
    CHECK(lines.allText() == "hello big world");

    // delete characters: 3 characters starting at character 2
    setDocument("abcdef");
    runWithInput(deleteLine, "3\n1\n2\n3\n0\n");
    CHECK(lines.allText() == "aef");

    // asking for too many characters stops at the end of the line
    setDocument("abcdef");
    runWithInput(deleteLine, "3\n1\n4\n99\n0\n");
    CHECK(lines.allText() == "abc");

    // invalid choices change nothing
    setDocument("keep me");
    string out = runWithInput(deleteLine, "1\n9\n0\n");
    CHECK(contains(out, "Invalid line number"));
    runWithInput(deleteLine, "3\n1\n0\n0\n");
    runWithInput(deleteLine, "2\n1\nzebra\n0\n");
    CHECK(lines.allText() == "keep me");

    // deleting the last remaining line leaves the menu by itself
    setDocument("only");
    out = runWithInput(deleteLine, "1\n1\n");
    CHECK(lines.size() == 0);
    CHECK(contains(out, "The document is empty"));
}

static void testSortFeature() {
    cout << "Sort lines (menu)..." << endl;

    setDocument("banana\nApple\ncherry pie\nfig");
    runWithInput(sortLines, "1\n0\n");
    CHECK(lines.allText() == "Apple\nbanana\ncherry pie\nfig");
    doUndo();
    CHECK(lines.allText() == "banana\nApple\ncherry pie\nfig");

    runWithInput(sortLines, "4\n0\n");
    CHECK(lines.allText() == "cherry pie\nbanana\nApple\nfig");

    string out = runWithInput(sortLines, "4\n0\n");
    CHECK(contains(out, "already in that order"));

    out = runWithInput(sortLines, "9\n0\n");
    CHECK(contains(out, "Invalid option"));

    setDocument("single");
    out = runWithInput(sortLines, "");
    CHECK(contains(out, "at least 2 lines"));
}

static void testWordCount() {
    cout << "Word count..." << endl;

    setDocument("Data structures help us\nGood software");
    string out = runWithInput(wordCount, "");
    CHECK(contains(out, "Lines:      2"));
    CHECK(contains(out, "Words:      6"));
    CHECK(contains(out, "Characters: 36"));

    resetEditor();
    out = runWithInput(wordCount, "");
    CHECK(contains(out, "Words:      0"));
}

static void testFindReplace() {
    cout << "Find & replace..." << endl;

    resetEditor();
    CHECK(contains(runWithInput(findReplace, ""), "The document is empty"));

    string original = "The cat sat\ndog\nthe CAT and the cat";

    // find: ignoring capitals / exact / not found
    setDocument(original);
    string out = runWithInput(findReplace, "1\ncat\n1\n0\n");
    CHECK(contains(out, "Found 3 time(s) in 2 line(s)"));
    out = runWithInput(findReplace, "1\ncat\n2\n0\n");
    CHECK(contains(out, "Found 2 time(s) in 2 line(s)"));
    out = runWithInput(findReplace, "1\nzebra\n1\n0\n");
    CHECK(contains(out, "was not found"));

    // replace in ALL lines, one undo brings them all back
    runWithInput(findReplace, "2\ncat\nbird\n1\nall\n0\n");
    CHECK(lines.allText() == "The bird sat\ndog\nthe bird and the bird");
    doUndo();
    CHECK(lines.allText() == original);

    // replace in ONE line chosen by the user
    runWithInput(findReplace, "2\ncat\nbird\n1\n3\n0\n0\n");
    CHECK(lines.allText() == "The cat sat\ndog\nthe bird and the bird");
    doUndo();
    CHECK(lines.allText() == original);

    // exact match leaves "CAT" alone
    runWithInput(findReplace, "2\ncat\nbird\n2\nall\n0\n");
    CHECK(lines.allText() == "The bird sat\ndog\nthe CAT and the bird");

    // a line that does not contain the word, a wrong answer, then cancel
    setDocument(original);
    out = runWithInput(findReplace, "2\ncat\nbird\n1\n2\nabc\n0\n0\n");
    CHECK(contains(out, "does not contain"));
    CHECK(contains(out, "Invalid answer"));
    CHECK(lines.allText() == original);

    // /back cancels
    runWithInput(findReplace, "2\n/back\n0\n");
    CHECK(lines.allText() == original);
}

static void testAutocomplete() {
    cout << "Autocomplete (trie)..." << endl;

    // suggestions come from the built-in words AND from the document
    setDocument("My prototype is nice");
    string out = runWithInput(autocomplete, "1\npro\n0\n");
    CHECK(contains(out, "program"));
    CHECK(contains(out, "project"));
    CHECK(contains(out, "process"));
    CHECK(contains(out, "prototype"));                // a word from the document

    out = runWithInput(autocomplete, "1\nzzz\n0\n");
    CHECK(contains(out, "No suggestions"));

    // complete the last word of a line: the first suggestion is picked
    setDocument("Hello pro");
    runWithInput(autocomplete, "2\n1\n1\n0\n");
    CHECK(lines.allText() == "Hello problem");
    doUndo();
    CHECK(lines.allText() == "Hello pro");

    // a capital letter is kept
    setDocument("Pro");
    runWithInput(autocomplete, "2\n1\n1\n0\n");
    CHECK(lines.allText() == "Problem");

    // a line that ends with a space has nothing to complete
    setDocument("Hello ");
    out = runWithInput(autocomplete, "2\n1\n0\n");
    CHECK(contains(out, "does not end with"));
    CHECK(lines.allText() == "Hello ");

    // cancel
    setDocument("Hello pro");
    runWithInput(autocomplete, "2\n1\n0\n0\n");
    CHECK(lines.allText() == "Hello pro");
}

static void testSaveLoad() {
    cout << "Save / load..." << endl;
    remove("test_tmp_save.txt");
    remove("test_tmp_noext.txt");

    // empty document
    resetEditor();
    CHECK(contains(runWithInput(saveLoad, "1\n0\n"), "Nothing to save"));

    // save, and check the file
    setDocument("one\ntwo");
    string out = runWithInput(saveLoad, "1\ntest_tmp_save.txt\n0\n");
    CHECK(contains(out, "Saved 2 lines"));
    CHECK(readFile("test_tmp_save.txt") == "one\ntwo\n");

    // the file exists now: answer 0 = do not overwrite
    setDocument("changed");
    out = runWithInput(saveLoad, "1\ntest_tmp_save.txt\n0\n0\n");
    CHECK(contains(out, "already exists"));
    CHECK(readFile("test_tmp_save.txt") == "one\ntwo\n");
    // answer 1 = overwrite
    runWithInput(saveLoad, "1\ntest_tmp_save.txt\n1\n0\n");
    CHECK(readFile("test_tmp_save.txt") == "changed\n");

    // a name without extension gets .txt
    runWithInput(saveLoad, "1\ntest_tmp_noext\n0\n");
    CHECK(readFile("test_tmp_noext.txt") == "changed\n");

    // load into an empty document: no question is asked, and the undo history is cleared
    writeFile("test_tmp_save.txt", "one\ntwo\n");
    resetEditor();
    doInsert(1, "will be forgotten");
    lines.clear();
    runWithInput(saveLoad, "2\ntest_tmp_save.txt\n0\n");
    CHECK(lines.allText() == "one\ntwo");
    CHECK(contains(doUndo(), "Nothing to undo"));

    // load when the document has lines: asks first
    setDocument("old document");
    runWithInput(saveLoad, "2\ntest_tmp_save.txt\n0\n0\n");      // answer 0 = no
    CHECK(lines.allText() == "old document");
    runWithInput(saveLoad, "2\ntest_tmp_save.txt\n1\n0\n");      // answer 1 = yes
    CHECK(lines.allText() == "one\ntwo");

    // missing file
    out = runWithInput(saveLoad, "2\nno_such_file.txt\n0\n");
    CHECK(contains(out, "Could not open"));
    CHECK(lines.allText() == "one\ntwo");

    remove("test_tmp_save.txt");
    remove("test_tmp_noext.txt");
}

// ============================ main ============================

int main() {
    testLineList();
    testSorting();
    testStack();
    testTrie();
    testHistory();
    testAddLine();
    testEditLine();
    testDeleteLine();
    testSortFeature();
    testWordCount();
    testFindReplace();
    testAutocomplete();
    testSaveLoad();

    cout << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    if (failed == 0) {
        cout << "All Mini Text Editor tests passed!" << endl;
        return 0;
    }
    cout << "Some tests failed (see the FAIL lines above)." << endl;
    return 1;
}