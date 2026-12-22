#include <iostream>
#include <cctype>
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

// Delete line number 'pos' (1 = first line)
bool LineList::deleteAt(int pos) {
    Node* node = findNode(pos);
    if (node == NULL) {
        return false;            // invalid line number
    }

    // connect the previous node to the next node
    if (node->prev == NULL) {    // deleting the first line
        head = node->next;
    } else {
        node->prev->next = node->next;
    }

    // connect the next node back to the previous node
    if (node->next == NULL) {    // deleting the last line
        tail = node->prev;
    } else {
        node->next->prev = node->prev;
    }

    delete node;
    count--;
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

// ---------- Word count ----------

// Count all words in the document (a word = letters between spaces)
int LineList::totalWords() {
    int words = 0;
    Node* current = head;
    while (current != NULL) {
        bool inWord = false;
        for (size_t i = 0; i < current->text.length(); i++) {
            char c = current->text[i];
            if (c == ' ' || c == '\t') {
                inWord = false;          // a space ends the word
            } else if (!inWord) {
                inWord = true;           // a new word starts here
                words++;
            }
        }
        current = current->next;
    }
    return words;
}

// Count all characters (spaces included, line breaks not included)
int LineList::totalChars() {
    int chars = 0;
    Node* current = head;
    while (current != NULL) {
        chars = chars + current->text.length();
        current = current->next;
    }
    return chars;
}

// ---------- Sorting (insertion sort) ----------

// lower-case copy of a string, so that "apple" and "Apple" are treated the same
static string toLowerCase(string s) {
    for (size_t i = 0; i < s.length(); i++) {
        s[i] = tolower(s[i]);
    }
    return s;
}

// true if line 'a' must come BEFORE line 'b' in the chosen order
static bool comesBefore(string a, string b, int mode) {
    if (mode == 1) return toLowerCase(a) < toLowerCase(b);    // A to Z (first letter, then the next ones)
    if (mode == 2) return toLowerCase(a) > toLowerCase(b);    // Z to A
    if (mode == 3) return a.length() < b.length();            // shortest line first
    return a.length() > b.length();                           // longest line first
}

// Insertion sort on the linked list. We move the TEXT between nodes, the nodes stay connected.
void LineList::sort(int mode) {
    if (head == NULL) {
        return;
    }

    Node* current = head->next;                  // the first line is already "sorted"
    while (current != NULL) {
        string key = current->text;              // the line we want to place
        Node* j = current->prev;

        // shift lines to the right while the key must come before them
        while (j != NULL && comesBefore(key, j->text, mode)) {
            j->next->text = j->text;
            j = j->prev;
        }

        // put the key in the free place
        if (j == NULL) {
            head->text = key;
        } else {
            j->next->text = key;
        }
        current = current->next;
    }
}

// ---------- Whole document as text (used to undo/redo a sort) ----------

string LineList::allText() {
    string result = "";
    Node* current = head;
    while (current != NULL) {
        result = result + current->text;
        if (current->next != NULL) {
            result = result + "\n";
        }
        current = current->next;
    }
    return result;
}

void LineList::clear() {
    Node* current = head;
    while (current != NULL) {
        Node* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head = NULL;
    tail = NULL;
    count = 0;
}

void LineList::setAllText(string text) {
    clear();
    string piece = "";
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == '\n') {
            addAtEnd(piece);
            piece = "";
        } else {
            piece = piece + text[i];
        }
    }
    addAtEnd(piece);                             // the last line
}

// First node of the list (NULL if the document is empty)
Node* LineList::getHead() {
    return head;
}