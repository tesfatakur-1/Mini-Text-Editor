#include "CommandParser.h"
#include "TextEditor.h"

#include <iostream>

int main() {
    TextEditor editor;
    CommandParser parser(editor);
    parser.run(std::cin, std::cout);
    return 0;
}
