#include "DoublyLinkedList.h"

#include <cctype>
#include <utility>

DoublyLinkedList::DoublyLinkedList()
    : head_(nullptr), tail_(nullptr), cursor_(nullptr), cursorIndex_(0), size_(0) {}

DoublyLinkedList::~DoublyLinkedList() {
    clear();
}

bool DoublyLinkedList::empty() const {
    return size_ == 0;
}

int DoublyLinkedList::size() const {
    return size_;
}

LineNode* DoublyLinkedList::getHead() const {
    return head_;
}

LineNode* DoublyLinkedList::getTail() const {
    return tail_;
}

LineNode* DoublyLinkedList::getCursor() const {
    return cursor_;
}

int DoublyLinkedList::getCursorLine() const {
    return cursorIndex_;
}

LineNode* DoublyLinkedList::getNodeAt(int lineNumber) const {
    if (lineNumber < 1 || lineNumber > size_) {
        return nullptr;
    }

    LineNode* current = head_;
    for (int i = 1; i < lineNumber && current != nullptr; ++i) {
        current = current->next;
    }
    return current;
}

void DoublyLinkedList::appendLine(const std::string& text) {
    LineNode* newNode = new LineNode(text);
    if (head_ == nullptr) {
        head_ = tail_ = newNode;
    } else {
        tail_->next = newNode;
        newNode->prev = tail_;
        tail_ = newNode;
    }

    ++size_;
    cursor_ = newNode;
    cursorIndex_ = size_;
}

bool DoublyLinkedList::insertLine(int lineNumber, const std::string& text) {
    if (lineNumber < 1 || lineNumber > size_ + 1) {
        return false;
    }

    if (lineNumber == size_ + 1) {
        appendLine(text);
        return true;
    }

    LineNode* newNode = new LineNode(text);
    if (lineNumber == 1) {
        newNode->next = head_;
        head_->prev = newNode;
        head_ = newNode;
    } else {
        LineNode* target = getNodeAt(lineNumber);
        LineNode* prevNode = target->prev;
        prevNode->next = newNode;
        newNode->prev = prevNode;
        newNode->next = target;
        target->prev = newNode;
    }

    ++size_;
    cursor_ = newNode;
    cursorIndex_ = lineNumber;
    return true;
}

bool DoublyLinkedList::editLine(int lineNumber, const std::string& newText, std::string& oldTextOut) {
    LineNode* target = getNodeAt(lineNumber);
    if (target == nullptr) {
        return false;
    }

    oldTextOut = target->text;
    target->text = newText;
    cursor_ = target;
    cursorIndex_ = lineNumber;
    return true;
}

bool DoublyLinkedList::deleteLine(int lineNumber, std::string& deletedTextOut) {
    LineNode* target = getNodeAt(lineNumber);
    if (target == nullptr) {
        return false;
    }

    deletedTextOut = target->text;

    if (target->prev != nullptr) {
        target->prev->next = target->next;
    } else {
        head_ = target->next;
    }

    if (target->next != nullptr) {
        target->next->prev = target->prev;
    } else {
        tail_ = target->prev;
    }

    if (cursor_ == target) {
        cursor_ = (target->next != nullptr) ? target->next : target->prev;
    }

    delete target;
    --size_;
    updateCursorIndex();
    return true;
}

bool DoublyLinkedList::goToLine(int lineNumber) {
    LineNode* target = getNodeAt(lineNumber);
    if (target == nullptr) {
        return false;
    }

    cursor_ = target;
    cursorIndex_ = lineNumber;
    return true;
}

bool DoublyLinkedList::moveUp() {
    if (cursor_ == nullptr || cursor_->prev == nullptr) {
        return false;
    }

    cursor_ = cursor_->prev;
    --cursorIndex_;
    return true;
}

bool DoublyLinkedList::moveDown() {
    if (cursor_ == nullptr || cursor_->next == nullptr) {
        return false;
    }

    cursor_ = cursor_->next;
    ++cursorIndex_;
    return true;
}

void DoublyLinkedList::sortLines(bool ascending) {
    if (size_ < 2) {
        return;
    }

    auto toLowerCopy = [](const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (unsigned char ch : s) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
        return out;
    };

    bool swapped = true;
    while (swapped) {
        swapped = false;
        LineNode* current = head_;
        while (current != nullptr && current->next != nullptr) {
            const std::string left = toLowerCopy(current->text);
            const std::string right = toLowerCopy(current->next->text);
            const bool outOfOrder = ascending ? (left > right) : (left < right);
            if (outOfOrder) {
                std::swap(current->text, current->next->text);
                swapped = true;
            }
            current = current->next;
        }
    }

    cursor_ = head_;
    cursorIndex_ = 1;
}

void DoublyLinkedList::clear() {
    LineNode* current = head_;
    while (current != nullptr) {
        LineNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }

    head_ = nullptr;
    tail_ = nullptr;
    cursor_ = nullptr;
    cursorIndex_ = 0;
    size_ = 0;
}

void DoublyLinkedList::updateCursorIndex() {
    if (cursor_ == nullptr) {
        cursorIndex_ = 0;
        return;
    }

    int index = 1;
    LineNode* current = head_;
    while (current != nullptr && current != cursor_) {
        current = current->next;
        ++index;
    }
    cursorIndex_ = (current != nullptr) ? index : 0;
}
