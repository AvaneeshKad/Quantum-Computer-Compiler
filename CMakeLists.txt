cmake_minimum_required(VERSION 3.20)
project(myquantumcompiler VERSION 0.1.0 LANGUAGES CXX)

# ---Language standard ---
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#--- Compiler library (everything except main) ---
add_library(qc_core
    src/error.cpp
    src/gate.cpp
    src/circuit.cpp
    src/lexer.cpp
    src/parser.cpp
    src/pass.cpp
    src/optimizer.cpp
    src/decomposer.cpp
    src/coupling_map.cpp
    src/router.cpp
    src/qasm_emitter.cpp
    src/compiler.cpp)
target_include_directories(qc_core PUBLIC include)
target_compile_options(qc_core PRIVATE -Wall -Wextra)

#--- Adding Executables ---
add_executable(qc src/main.cpp)
target_link_libraries(qc PRIVATE qc_core)

#--- Tests ---
enable_testing()
add_executable(qc_tests tests/test_main.cpp)
target_link_libraries(qc_tests PRIVATE qc_core)
add_test(NAME qc_tests COMMAND qc_tests)
