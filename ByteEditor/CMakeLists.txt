cmake_minimum_required(VERSION 3.15)
project(ByteEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Die vier Module liegen in einer Bibliothek. So nutzen Programm und Tests
# genau denselben Code.
add_library(editorcore STATIC
    src/ByteConverter.cpp
    src/EditorApp.cpp
    src/FileBuffer.cpp
    src/PageView.cpp)
target_include_directories(editorcore PUBLIC src)

add_executable(byteeditor src/main.cpp)
target_link_libraries(byteeditor PRIVATE editorcore)

enable_testing()
add_executable(byteeditor_tests tests/tests.cpp)
target_link_libraries(byteeditor_tests PRIVATE editorcore)
add_test(NAME byteeditor_tests COMMAND byteeditor_tests)
