#ifndef UTILS_H
#define UTILS_H

// Reads a number from the user. Returns -1 if the input is not a number.
int readNumber();

// Asks "Which line number?" (0 = go back).
// Returns the line number, 0 if the user wants to go back, or -1 if the number is invalid.
int askLineNumber();

#endif