#include "kern/ast/printer.hpp"
#include "kern/lexer/lexer.hpp"
#include "kern/parser/parser.hpp"

#include <iostream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, std::string_view description) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

kern::ProgramResult parse(std::string_view source) {
    const auto result = kern::Lexer(source).tokenize();
    kern::Parser parser(std::get<std::vector<kern::Token>>(result));
    return parser.parse_program();
}

void expect_program(std::string_view source, std::string_view expected) {
    const auto parsed = parse(source);
    if (const auto* error = std::get_if<kern::ParseError>(&parsed)) {
        check(false, source);
        std::cerr << "Unexpected parse error: " << error->message << '\n';
        return;
    }
    const auto actual = kern::print_program(std::get<kern::Program>(parsed));
    check(actual == expected, source);
    if (actual != expected) {
        std::cerr << "Expected: " << expected << "\nActual:   " << actual << '\n';
    }
}

void expect_error(std::string_view source, std::string_view message,
                  std::size_t line, std::size_t column) {
    const auto parsed = parse(source);
    const auto* error = std::get_if<kern::ParseError>(&parsed);
    check(error != nullptr, source);
    if (error != nullptr) {
        check(error->message.find(message) != std::string_view::npos, source);
        check(error->location.line == line && error->location.column == column, source);
    }
}

void test_functions() {
    expect_program("int main() { return 2 + 3 * 4; }",
                   "(program (function int main (params) (block (return (+ 2 (* 3 4))))))");
    expect_program("int add(int x, int y) { return x + y; }\n"
                   "int main() { {} { return add(4, 7); } }",
                   "(program (function int add (params (int x) (int y)) (block (return (+ x y))))"
                   " (function int main (params) (block (block) (block (return (call add 4 7))))))");
    expect_program("int empty() { /* nothing */ }",
                   "(program (function int empty (params) (block)))");
}

void test_block_items() {
    expect_program("int main() { int n; n = 3; int m = n + 1; log(m); ; return m; }",
                   "(program (function int main (params) (block (decl int n) (expr (= n 3))"
                   " (decl int m (+ n 1)) (expr (call log m)) (empty) (return m))))");
    expect_program("int f() { { int x = y = 0; } return x = 2; }",
                   "(program (function int f (params) (block (block (decl int x (= y 0)))"
                   " (return (= x 2)))))");

    expect_error("int f(){\nint = 2; }", "variable name", 2, 5);
    expect_error("int f(){\nint x = ; }", "expected expression after '='", 2, 9);
    expect_error("int f(){\nint x }", "expected ';' after variable declaration", 2, 7);
    expect_error("int f(){\nx = 1 }", "expected ';' after expression", 2, 7);
    expect_error("int f(){\nint a, b; }", "expected ';'", 2, 6);
}

void test_control_flow() {
    expect_program("int f() { if (!x || y && z) return 1; else return 0; }",
                   "(program (function int f (params) (block"
                   " (if (|| (! x) (&& y z)) (return 1) (return 0)))))");
    expect_program("int f(int n) { while (n > 0) { n = n - 1; } return n; }",
                   "(program (function int f (params (int n)) (block"
                   " (while (> n 0) (block (expr (= n (- n 1))))) (return n))))");
    expect_program("int f() { if (a) if (b) return 1; else return 2; }",
                   "(program (function int f (params) (block"
                   " (if a (if b (return 1) (return 2))))))");
    expect_program("int f() { if (a) { if (b) ; } else while (x = next()) use(x); }",
                   "(program (function int f (params) (block (if a (block (if b (empty)))"
                   " (while (= x (call next)) (expr (call use x)))))))");

    expect_error("int f(){\nif x) ; }", "expected '(' after 'if'", 2, 4);
    expect_error("int f(){\nwhile x ; }", "expected '(' after 'while'", 2, 7);
    expect_error("int f(){\nif () ; }", "expected expression", 2, 5);
    expect_error("int f(){\nwhile (x {} }", "expected ')' after condition", 2, 10);
    expect_error("int f(){\nif (x) int y; }", "enclose the declaration in braces", 2, 8);
    expect_error("int f(){\nif (x) else ; }", "expected statement before 'else'", 2, 8);
    expect_error("int f(){\nwhile (x) }", "expected statement", 2, 11);
    expect_error("int f(){\nif (x) ; else", "expected statement", 2, 14);
    expect_error("int f(){\nelse ; }", "unexpected 'else'", 2, 1);
}

void test_statement_limits() {
    std::string nested = "int f(){\n";
    for (int i = 0; i < 257; ++i) {
        nested += "if(x)\n";
    }
    expect_error(nested + ";}", "statement nesting", 258, 1);
    const auto open = "int f(){\n" + std::string(257, '{');
    const auto close = std::string(258, '}');
    expect_error(open + ";" + close, "statement nesting", 2, 257);
    expect_error(open + close, "statement nesting", 2, 257);
    expect_error(open + "int x;" + close, "statement nesting", 2, 257);
    check(std::holds_alternative<kern::Program>(
              parse("int f(){" + std::string(256, '{') + ";" + std::string(257, '}'))),
          "a block at the nesting limit is accepted");

    std::string siblings = "int f(){";
    for (int i = 0; i < 2100; ++i) {
        siblings += "x=x+1;";
    }
    check(std::holds_alternative<kern::Program>(parse(siblings + "}")),
          "sibling statements have independent expression and nesting limits");
}

void test_locations() {
    const auto parsed = parse("int f(int n) {\r\n  return n;\r\n}");
    const auto* program = std::get_if<kern::Program>(&parsed);
    check(program != nullptr && program->functions.size() == 1, "one function parses");
    if (program == nullptr || program->functions.size() != 1) {
        return;
    }
    const auto& function = program->functions.front();
    check(function.location.column == 5 && function.parameters.size() == 1
              && function.parameters.front().location.column == 11,
          "function and parameter locations point to their names");
    check(function.body->location.column == 14, "block starts at its opening brace");
    check(function.body->statements.size() == 1
              && function.body->statements.front()->location.line == 2
              && function.body->statements.front()->location.column == 3,
          "return statement starts at its keyword");
}

void test_function_errors() {
    expect_error("", "expected 'int'", 1, 1);
    expect_error("int () {}", "function name", 1, 5);
    expect_error("int x;", "expected '('", 1, 6);
    expect_error("int f(n) {}", "expected 'int'", 1, 7);
    expect_error("int f(int) {}", "parameter name", 1, 10);
    expect_error("int f(int n,) {}", "expected 'int'", 1, 13);
    expect_error("int f(int n {}", "expected ')'", 1, 13);
    expect_error("int f();", "expected '{'", 1, 8);
    expect_error("int f() { return ; }", "expected expression", 1, 18);
    expect_error("int f() { return 0\n}", "expected ';'", 2, 1);
    expect_error("int f() { {}\n", "expected '}'", 2, 1);
    expect_error("int f() {}\nreturn 1;", "expected 'int'", 2, 1);
}

}  // namespace

int main() {
    test_functions();
    test_block_items();
    test_control_flow();
    test_statement_limits();
    test_locations();
    test_function_errors();

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }
    std::cout << checks << " checks passed\n";
    return 0;
}
