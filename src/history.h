#ifndef HISTORY_H
#define HISTORY_H

#include <string>
#include "Action.h"
using namespace std;

// Gives a new number for a new group of changes. Use the same number for
// changes that should be undone together (for example, lines loaded from one file).
int newGroupId();

// Save a change so it can be undone later (also clears the redo stack)
void recordAction(ActionType type, int lineNo, string oldText, string newText, int groupId);

// Menu options 4 and 5
void undo();
void redo();

// Non-printing undo/redo helpers for programmatic use and benchmarking
int undoSilent();
int redoSilent();

// Forget all undo/redo history (used when a new file is loaded)
void clearHistory();

#endif