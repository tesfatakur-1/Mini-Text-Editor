cmake_minimum_required(VERSION 3.16)
project(MiniTextEditor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(EDITOR_SOURCES
    src/LineList.cpp
    src/Utils.cpp
    src/addLine.cpp
    src/editLine.cpp
    src/deleteLine.cpp
    src/history.cpp
    src/stack.cpp
    src/wordCount.cpp
    src/sortLines.cpp
    src/Autocomplete.cpp
    src/FindReplace.cpp
    src/saveLoad.cpp
    src/Trie.cpp
    src/datasetGenerator.cpp
    src/benchmark.cpp
)

add_library(editor_core ${EDITOR_SOURCES})
target_include_directories(editor_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(editor_core PRIVATE /W4)
else()
    target_compile_options(editor_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(mini_text_editor src/main.cpp)
target_link_libraries(mini_text_editor PRIVATE editor_core)

enable_testing()
add_executable(test_editor tests/test_editor.cpp)
target_link_libraries(test_editor PRIVATE editor_core)
add_test(NAME EditorUnitTests COMMAND test_editor)
