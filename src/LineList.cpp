#include <iostream>
#include "LineList.h"
using namespace std;

// The document of our editor
LineList lines;

LineList::LineList() {
    head = NULL;
    tail = NULL;
    count = 0;
}

LineList::~LineList() {
    Node* current = head;
    while (current != NULL) {
        Node* nextNode = current->next;
        delete current;
        current = nextNode;
    }
}

int LineList::size() {
    return count;
}

// Add a line at the end of the list
void LineList::addAtEnd(string line) {
    Node* newNode = new Node;
    newNode->text = line;
    newNode->prev = tail;
    newNode->next = NULL;

    if (tail == NULL) {          // list was empty
        head = newNode;
    } else {
        tail->next = newNode;
    }
    tail = newNode;
    count++;
}

// Insert a line so that it becomes line number 'pos' (1 = first line)
bool LineList::insertAt(int pos, string line) {
    if (pos < 1 || pos > count + 1) {
        return false;            // invalid position
    }
    if (pos == count + 1) {      // inserting at the end
        addAtEnd(line);
        return true;
    }

    // find the node that is currently at position 'pos'
    Node* current = head;
    for (int i = 1; i < pos; i++) {
        current = current->next;
    }

    Node* newNode = new Node;
    newNode->text = line;
    newNode->next = current;
    newNode->prev = current->prev;

    if (current->prev == NULL) { // inserting before the first line
        head = newNode;
    } else {
        current->prev->next = newNode;
    }
    current->prev = newNode;
    count++;
    return true;
}

// Return the node at line number 'pos' (1 = first line), or NULL if invalid
Node* LineList::findNode(int pos) {
    if (pos < 1 || pos > count) {
        return NULL;
    }
    Node* current = head;
    for (int i = 1; i < pos; i++) {
        current = current->next;
    }
    return current;
}

// Return the text of line number 'pos' (empty string if invalid)
string LineList::getAt(int pos) {
    Node* node = findNode(pos);
    if (node == NULL) {
        return "";
    }
    return node->text;
}

// Replace the text of line number 'pos'
bool LineList::editAt(int pos, string newText) {
    Node* node = findNode(pos);
    if (node == NULL) {
        return false;            // invalid line number
    }
    node->text = newText;
    return true;
}

// Print all lines with their numbers
void LineList::display() {
    cout << endl << "--- Document (" << count << " lines) ---" << endl;
    if (count == 0) {
        cout << "(empty)" << endl;
    }
    int number = 1;
    Node* current = head;
    while (current != NULL) {
        cout << number << ": " << current->text << endl;
        current = current->next;
        number++;
    }
    cout << "-------------------------" << endl;
}