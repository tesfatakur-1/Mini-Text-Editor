#ifndef ACTION_H
#define ACTION_H

#include <string>
using namespace std;

// What kind of change was made to the document
enum ActionType {
    INSERT_LINE,     // a new line was added
    DELETE_LINE,     // a whole line was removed
    EDIT_LINE,       // the text of a line was changed
    SORT_LINES       // all lines were sorted (oldText/newText hold the whole document)
};

// One change, saved so that it can be undone or redone
struct Action {
    ActionType type;
    int lineNo;          // which line was changed
    string oldText;      // text before the change ("" for an inserted line)
    string newText;      // text after the change  ("" for a deleted line)
    int groupId;         // actions with the same groupId are undone together (e.g. a file load)
};

#endif