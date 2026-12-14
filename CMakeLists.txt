cmake_minimum_required(VERSION 3.20)

project(kern VERSION 0.1.0 DESCRIPTION "A small C interpreter" LANGUAGES CXX)

function(kern_configure_target target)
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_STANDARD_REQUIRED ON
    )
    target_compile_options(${target} PRIVATE
        "$<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wsign-conversion>"
        "$<$<CXX_COMPILER_ID:MSVC>:/W4>"
    )
endfunction()

add_library(kern_core
    src/ast/printer.cpp
    src/cli.cpp
    src/lexer/lexer.cpp
    src/lexer/token.cpp
    src/parser/parser.cpp
    src/parser/program.cpp
    src/source.cpp
)
target_include_directories(kern_core PUBLIC include)
kern_configure_target(kern_core)

add_executable(kern src/main.cpp)
target_link_libraries(kern PRIVATE kern_core)
kern_configure_target(kern)

include(CTest)
if(BUILD_TESTING)
    add_executable(kern_tests tests/cli_tests.cpp)
    target_link_libraries(kern_tests PRIVATE kern_core)
    kern_configure_target(kern_tests)

    add_executable(kern_lexer_tests tests/lexer_tests.cpp)
    target_link_libraries(kern_lexer_tests PRIVATE kern_core)
    kern_configure_target(kern_lexer_tests)

    add_executable(kern_ast_tests tests/ast_tests.cpp)
    target_link_libraries(kern_ast_tests PRIVATE kern_core)
    kern_configure_target(kern_ast_tests)

    add_executable(kern_ast_printer_tests tests/ast_printer_tests.cpp)
    target_link_libraries(kern_ast_printer_tests PRIVATE kern_core)
    kern_configure_target(kern_ast_printer_tests)

    add_executable(kern_parser_tests tests/parser_tests.cpp)
    target_link_libraries(kern_parser_tests PRIVATE kern_core)
    kern_configure_target(kern_parser_tests)

    add_executable(kern_program_tests tests/program_tests.cpp)
    target_link_libraries(kern_program_tests PRIVATE kern_core)
    kern_configure_target(kern_program_tests)

    add_test(NAME kern_tests COMMAND kern_tests)
    add_test(NAME kern_lexer_tests COMMAND kern_lexer_tests)
    add_test(NAME kern_ast_tests COMMAND kern_ast_tests)
    add_test(NAME kern_ast_printer_tests COMMAND kern_ast_printer_tests)
    add_test(NAME kern_parser_tests COMMAND kern_parser_tests)
    add_test(NAME kern_program_tests COMMAND kern_program_tests)
endif()
