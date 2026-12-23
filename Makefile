CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
CPPFLAGS = -Isrc

CORE_SRCS = src/LineList.cpp src/Utils.cpp src/addLine.cpp src/editLine.cpp src/deleteLine.cpp src/history.cpp src/stack.cpp src/wordCount.cpp src/sortLines.cpp src/Autocomplete.cpp src/FindReplace.cpp src/saveLoad.cpp src/Trie.cpp src/datasetGenerator.cpp src/benchmark.cpp
APP_BIN = mini_text_editor
TEST_BIN = test_editor

all: $(APP_BIN)

$(APP_BIN): src/main.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) src/main.cpp $(CORE_SRCS) -o $(APP_BIN)

test: tests/test_editor.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/test_editor.cpp $(CORE_SRCS) -o $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(APP_BIN) $(APP_BIN).exe $(TEST_BIN) $(TEST_BIN).exe

.PHONY: all test clean
