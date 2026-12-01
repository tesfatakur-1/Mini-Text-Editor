#ifndef DOUBLY_LINKED_LIST_H
#define DOUBLY_LINKED_LIST_H

#include <string>

struct LineNode {
    std::string text;
    LineNode* prev;
    LineNode* next;

    explicit LineNode(const std::string& lineText)
        : text(lineText), prev(nullptr), next(nullptr) {}
};

class DoublyLinkedList {
public:
    DoublyLinkedList();
    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    bool empty() const;
    int size() const;
    LineNode* getHead() const;
    LineNode* getTail() const;
    LineNode* getCursor() const;
    int getCursorLine() const;

    LineNode* getNodeAt(int lineNumber) const;

    void appendLine(const std::string& text);
    bool insertLine(int lineNumber, const std::string& text);
    bool editLine(int lineNumber, const std::string& newText, std::string& oldTextOut);
    bool deleteLine(int lineNumber, std::string& deletedTextOut);

    bool goToLine(int lineNumber);
    bool moveUp();
    bool moveDown();
    void sortLines(bool ascending = true);

    void clear();

private:
    LineNode* head_;
    LineNode* tail_;
    LineNode* cursor_;
    int cursorIndex_;
    int size_;

    void updateCursorIndex();
};

#endif // DOUBLY_LINKED_LIST_H
