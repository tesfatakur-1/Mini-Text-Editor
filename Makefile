CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude

CORE_SRCS = src/DoublyLinkedList.cpp src/UndoRedoStack.cpp src/Trie.cpp src/TextEditor.cpp src/CommandParser.cpp
APP_BIN = mini_text_editor
TEST_BIN = test_editor

all: $(APP_BIN)

$(APP_BIN): src/main.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) src/main.cpp $(CORE_SRCS) -o $(APP_BIN)

test: tests/test_editor.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) tests/test_editor.cpp $(CORE_SRCS) -o $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(APP_BIN) $(APP_BIN).exe $(TEST_BIN) $(TEST_BIN).exe

.PHONY: all test clean
