#include <iostream>
#include "history.h"
#include "Stack.h"
#include "LineList.h"
using namespace std;

// The two stacks of our editor
Stack undoStack;     // changes that can be undone
Stack redoStack;     // changes that were undone and can be redone

static int groupCounter = 0;

int newGroupId() {
    groupCounter++;
    return groupCounter;
}

void recordAction(ActionType type, int lineNo, string oldText, string newText, int groupId) {
    Action a;
    a.type = type;
    a.lineNo = lineNo;
    a.oldText = oldText;
    a.newText = newText;
    a.groupId = groupId;

    undoStack.push(a);
    redoStack.clear();       // a new change makes the old "redo" history invalid
}

// Do the OPPOSITE of the action
static void applyUndo(Action a) {
    if (a.type == INSERT_LINE) {
        lines.deleteAt(a.lineNo);                // the line was added -> remove it
    }
    else if (a.type == DELETE_LINE) {
        lines.insertAt(a.lineNo, a.oldText);     // the line was removed -> put it back
    }
    else if (a.type == SORT_LINES) {
        lines.setAllText(a.oldText);             // the lines were sorted -> restore the old order
    }
    else {
        lines.editAt(a.lineNo, a.oldText);       // the text was changed -> restore the old text
    }
}

// Do the action AGAIN
static void applyRedo(Action a) {
    if (a.type == INSERT_LINE) {
        lines.insertAt(a.lineNo, a.newText);
    }
    else if (a.type == DELETE_LINE) {
        lines.deleteAt(a.lineNo);
    }
    else if (a.type == SORT_LINES) {
        lines.setAllText(a.newText);
    }
    else {
        lines.editAt(a.lineNo, a.newText);
    }
}

int undoSilent() {
    if (undoStack.isEmpty()) {
        return 0;
    }

    int group = undoStack.top().groupId;
    int steps = 0;

    // undo every action of the same group (usually just one)
    while (!undoStack.isEmpty() && undoStack.top().groupId == group) {
        Action a = undoStack.pop();
        applyUndo(a);
        redoStack.push(a);   // keep it so that redo is possible
        steps++;
    }
    return steps;
}

int redoSilent() {
    if (redoStack.isEmpty()) {
        return 0;
    }

    int group = redoStack.top().groupId;
    int steps = 0;

    while (!redoStack.isEmpty() && redoStack.top().groupId == group) {
        Action a = redoStack.pop();
        applyRedo(a);
        undoStack.push(a);   // it can be undone again
        steps++;
    }
    return steps;
}

void undo() {
    int steps = undoSilent();
    if (steps == 0) {
        cout << "Nothing to undo." << endl;
        return;
    }

    if (steps == 1) {
        cout << "Undo done." << endl;
    } else {
        cout << "Undo done (" << steps << " changes)." << endl;
    }
    lines.display();
}

void redo() {
    int steps = redoSilent();
    if (steps == 0) {
        cout << "Nothing to redo." << endl;
        return;
    }

    if (steps == 1) {
        cout << "Redo done." << endl;
    } else {
        cout << "Redo done (" << steps << " changes)." << endl;
    }
    lines.display();
}

void clearHistory() {
    undoStack.clear();
    redoStack.clear();
}