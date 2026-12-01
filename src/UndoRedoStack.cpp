#include "UndoRedoStack.h"

ActionStack::ActionStack() : top_(nullptr), size_(0) {}

ActionStack::~ActionStack() {
    clear();
}

void ActionStack::push(const EditAction& action) {
    top_ = new StackNode(action, top_);
    ++size_;
}

bool ActionStack::pop(EditAction& outAction) {
    if (top_ == nullptr) {
        return false;
    }

    StackNode* nodeToDelete = top_;
    outAction = top_->action;
    top_ = top_->next;
    delete nodeToDelete;
    --size_;
    return true;
}

bool ActionStack::peek(EditAction& outAction) const {
    if (top_ == nullptr) {
        return false;
    }

    outAction = top_->action;
    return true;
}

bool ActionStack::empty() const {
    return top_ == nullptr;
}

int ActionStack::size() const {
    return size_;
}

void ActionStack::clear() {
    while (top_ != nullptr) {
        StackNode* nextNode = top_->next;
        delete top_;
        top_ = nextNode;
    }
    size_ = 0;
}
