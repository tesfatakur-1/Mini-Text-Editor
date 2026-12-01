#ifndef UNDO_REDO_STACK_H
#define UNDO_REDO_STACK_H

#include <string>
#include <vector>

enum class ActionType {
    ADD_LINE,
    INSERT_LINE,
    EDIT_LINE,
    DELETE_LINE,
    REPLACE_ALL,
    SORT_LINES
};

struct LineChange {
    int lineNumber;
    std::string oldText;
    std::string newText;
};

struct EditAction {
    ActionType type;
    int lineNumber;
    std::string oldText;
    std::string newText;
    std::vector<LineChange> batchChanges;

    EditAction()
        : type(ActionType::ADD_LINE), lineNumber(0) {}

    EditAction(ActionType actionType,
               int line,
               const std::string& oldVal,
               const std::string& newVal)
        : type(actionType), lineNumber(line), oldText(oldVal), newText(newVal) {}
};

class ActionStack {
public:
    ActionStack();
    ~ActionStack();

    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;

    void push(const EditAction& action);
    bool pop(EditAction& outAction);
    bool peek(EditAction& outAction) const;
    bool empty() const;
    int size() const;
    void clear();

private:
    struct StackNode {
        EditAction action;
        StackNode* next;

        explicit StackNode(const EditAction& act, StackNode* nextNode)
            : action(act), next(nextNode) {}
    };

    StackNode* top_;
    int size_;
};

#endif // UNDO_REDO_STACK_H
