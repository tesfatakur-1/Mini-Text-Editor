#include <cassert>
#include <iostream>
#include <string>
#include "LineList.h"
#include "stack.h"

int main() {
    LineList list;
    assert(list.size() == 0);
    list.addAtEnd("Hello");
    list.addAtEnd("World");
    assert(list.size() == 2);
    assert(list.getAt(1) == "Hello");
    assert(list.editAt(2, "Data"));
    assert(list.getAt(2) == "Data");
    assert(list.deleteAt(1));
    assert(list.getAt(1) == "Data");

    Stack stack;
    Action action;
    action.type = EDIT_LINE;
    action.lineNo = 1;
    action.oldText = "Old";
    action.newText = "New";
    action.groupId = 1;
    stack.push(action);
    assert(!stack.isEmpty());
    assert(stack.top().newText == "New");
    assert(stack.pop().oldText == "Old");
    assert(stack.isEmpty());

    std::cout << "All Mini Text Editor tests passed!" << std::endl;
    return 0;
}
