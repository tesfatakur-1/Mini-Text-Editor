#ifndef STACK_H
#define STACK_H

#include "action.h"

struct StackNode {
    Action data;
    StackNode* next;
};

class Stack {
private:
    StackNode* topNode;
    int count;

public:
    Stack();
    ~Stack();

    void push(Action action);
    Action pop();
    Action top();
    bool isEmpty();
    int size();
    void clear();
};

#endif