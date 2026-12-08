#include "stack.h"
using namespace std;

Stack::Stack() {
    topNode = NULL;
    count = 0;
}

Stack::~Stack() {
    clear();
}

void Stack::push(Action a) {
    StackNode* newNode = new StackNode;
    newNode->data = a;
    newNode->next = topNode;     // the old top goes under the new one
    topNode = newNode;
    count++;
}

Action Stack::pop() {
    if (topNode == NULL) {       // should not happen if the caller checks isEmpty()
        Action empty;
        empty.type = EDIT_LINE;
        empty.lineNo = 0;
        empty.groupId = 0;
        return empty;
    }
    StackNode* oldTop = topNode;
    Action a = oldTop->data;
    topNode = oldTop->next;
    delete oldTop;
    count--;
    return a;
}

Action Stack::top() {
    if (topNode == NULL) {
        Action empty;
        empty.type = EDIT_LINE;
        empty.lineNo = 0;
        empty.groupId = 0;
        return empty;
    }
    return topNode->data;
}

bool Stack::isEmpty() {
    return topNode == NULL;
}

int Stack::size() {
    return count;
}

void Stack::clear() {
    while (topNode != NULL) {
        pop();
    }
}