# Mini Text Editor (Group 10 — Data Structures & Algorithms)

A console-based text editor written in C++17 demonstrating three core data structures working together.

## Group 10 Members
- Kaleb Kassa
- Mahlet Getinet
- Mebruka Mohammed
- Nazrawit Kebede
- Serawit Shimels
- Tesfalidet Teferi
- Yonatan Shimelis
- Yulia Dawit

## Features & Data Structures

| Feature | Implementation |
|---|---|
| **Line Editing & Navigation** (`add`, `insert`, `edit`, `delete`, `goto`, `up`, `down`) | Custom **Doubly Linked List** (`DoublyLinkedList`) |
| **Undo / Redo** (`undo`, `redo`) | Two custom **LIFO Stacks** (`ActionStack`) |
| **Autocomplete** (`suggest <prefix>`) | Custom **Trie** (`Trie`) |
| **Find & Replace** (`find`, `replace`, optional `-i`) | Linked list traversal + batch undo support |
| **Word Count** (`wc` / `wordcount`) | Linked list traversal from `head` |
| **File Persistence** (`save`, `load`) | Standard file I/O (`<fstream>`) |

## Project Structure

```text
mini-text-editor/
├── include/
│   ├── DoublyLinkedList.h
│   ├── UndoRedoStack.h
│   ├── Trie.h
│   ├── TextEditor.h
│   └── CommandParser.h
├── src/
│   ├── DoublyLinkedList.cpp
│   ├── UndoRedoStack.cpp
│   ├── Trie.cpp
│   ├── TextEditor.cpp
│   ├── CommandParser.cpp
│   └── main.cpp
├── tests/
│   └── test_editor.cpp
├── CMakeLists.txt
├── Makefile
└── README.md
```

## Build & Run

### Option 1: Using `g++` directly (Windows / macOS / Linux)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/DoublyLinkedList.cpp src/UndoRedoStack.cpp src/Trie.cpp src/TextEditor.cpp src/CommandParser.cpp -o mini_text_editor
./mini_text_editor
```

### Run Unit Tests
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_editor.cpp src/DoublyLinkedList.cpp src/UndoRedoStack.cpp src/Trie.cpp src/TextEditor.cpp src/CommandParser.cpp -o test_editor
./test_editor
```

### Option 2: Using CMake
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Console Menu
```text
                      === MINI TEXT EDITOR ===
-------------------------------------------------------------------------
   1. Add/Insert Line   2. Edit Line          3. Delete Line
   4. Undo              5. Redo               6. Autocomplete
   7. Find & Replace    8. Word Count         9. Sort Lines
  10. Save/Load         0. Exit
-------------------------------------------------------------------------
Enter choice:
```
