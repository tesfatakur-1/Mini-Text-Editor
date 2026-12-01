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
    void addAtEnd(string line);
    bool insertAt(int pos, string line);
    string getAt(int pos);
    bool editAt(int pos, string newText);
    void display();
};

// The one document used by the whole editor (defined in LineList.cpp)
extern LineList lines;

#endif