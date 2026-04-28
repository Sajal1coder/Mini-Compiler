cmake_minimum_required(VERSION 3.16)
project(mini_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)

set(COMPILER_SOURCES
  src/lexer.cpp
  src/parser.cpp
  src/ast.cpp
  src/semantic.cpp
  src/ir.cpp
  src/optimizer.cpp
  src/regalloc.cpp
  src/codegen_ptx.cpp
)

add_library(mc_core ${COMPILER_SOURCES})

target_compile_options(mc_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(compiler src/main.cpp)
target_link_libraries(compiler PRIVATE mc_core)

enable_testing()
add_executable(test_lexer tests/test_lexer.cpp)
target_link_libraries(test_lexer PRIVATE mc_core)
add_test(NAME lexer COMMAND test_lexer)

add_executable(test_parser tests/test_parser.cpp)
target_link_libraries(test_parser PRIVATE mc_core)
add_test(NAME parser COMMAND test_parser)

add_executable(test_optimizer tests/test_optimizer.cpp)
target_link_libraries(test_optimizer PRIVATE mc_core)
add_test(NAME optimizer COMMAND test_optimizer)
