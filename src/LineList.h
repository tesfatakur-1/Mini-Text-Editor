#ifndef LINELIST_H
#define LINELIST_H

#include <string>
using namespace std;

// One node = one line of text
struct Node {
    string text;
    Node* prev;
    Node* next;
};

class LineList {
private:
    Node* head;
    Node* tail;
    int count;

    Node* findNode(int pos);   // goes to the node at line number 'pos'

public:
    LineList();
    ~LineList();

    int size();
    Node* getHead();              // first node, so features can walk through all lines
    void addAtEnd(string line);
    bool insertAt(int pos, string line);
    string getAt(int pos);
    bool editAt(int pos, string newText);
    bool deleteAt(int pos);
    void display();

    int totalWords();             // words in the whole document
    int totalChars();             // characters in the whole document
    void sort(int mode);          // insertion sort: 1=A-Z, 2=Z-A, 3=shortest first, 4=longest first

    string allText();             // the whole document as one string (lines separated by \n)
    void setAllText(string text); // replace the whole document (used by undo/redo of sort)
    void clear();                 // remove all lines
};

// The one document used by the whole editor (defined in LineList.cpp)
extern LineList lines;

#endif