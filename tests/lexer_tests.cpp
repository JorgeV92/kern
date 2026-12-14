#include "kern/lexer/lexer.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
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

struct ExpectedToken {
    kern::TokenKind kind;
    std::string_view lexeme;
};

void check_tokens(std::string_view source,
                  std::initializer_list<ExpectedToken> expected,
                  std::string_view description) {
    kern::Lexer lexer(source);
    const auto result = lexer.tokenize();
    const auto* tokens = std::get_if<std::vector<kern::Token>>(&result);
    check(tokens != nullptr, description);
    if (tokens == nullptr) {
        return;
    }

    check(tokens->size() == expected.size(), description);
    const std::size_t count = std::min(tokens->size(), expected.size());
    std::size_t index = 0;
    for (const auto& expectation : expected) {
        if (index >= count) {
            break;
        }
        check((*tokens)[index].kind == expectation.kind, description);
        check((*tokens)[index].lexeme == expectation.lexeme, description);
        ++index;
    }

    if (!tokens->empty()) {
        check(tokens->back().kind == kern::TokenKind::EndOfFile, description);
    }
}

void check_error(std::string_view source,
                 std::size_t line,
                 std::size_t column,
                 std::string_view message,
                 std::string_view description) {
    kern::Lexer lexer(source);
    const auto result = lexer.tokenize();
    const auto* error = std::get_if<kern::LexicalError>(&result);
    check(error != nullptr, description);
    if (error == nullptr) {
        return;
    }

    check(error->location.line == line, description);
    check(error->location.column == column, description);
    check(error->message.find(message) != std::string::npos, description);
}

void check_location(const kern::Token& token,
                    std::size_t offset,
                    std::size_t line,
                    std::size_t column,
                    std::string_view description) {
    check(token.location.offset == offset, description);
    check(token.location.line == line, description);
    check(token.location.column == column, description);
}

void test_empty_and_whitespace() {
    check_tokens("", {{kern::TokenKind::EndOfFile, ""}}, "empty input emits only EOF");
    check_tokens(" \t\v\f\n\r\r\n",
                 {{kern::TokenKind::EndOfFile, ""}},
                 "whitespace is skipped");
}

void test_keywords_and_identifiers() {
    check_tokens("int return if else while",
                 {{kern::TokenKind::KwInt, "int"},
                  {kern::TokenKind::KwReturn, "return"},
                  {kern::TokenKind::KwIf, "if"},
                  {kern::TokenKind::KwElse, "else"},
                  {kern::TokenKind::KwWhile, "while"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "reserved words are keywords");
    check_tokens("integer _value value2 intx returnValue",
                 {{kern::TokenKind::Identifier, "integer"},
                  {kern::TokenKind::Identifier, "_value"},
                  {kern::TokenKind::Identifier, "value2"},
                  {kern::TokenKind::Identifier, "intx"},
                  {kern::TokenKind::Identifier, "returnValue"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "identifiers and keyword prefixes are recognized");
}

void test_integers_and_operators() {
    check_tokens("0 42 00123",
                 {{kern::TokenKind::IntegerLiteral, "0"},
                  {kern::TokenKind::IntegerLiteral, "42"},
                  {kern::TokenKind::IntegerLiteral, "00123"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "decimal integer lexemes are preserved");
    check_tokens("+ - * /",
                 {{kern::TokenKind::Plus, "+"},
                  {kern::TokenKind::Minus, "-"},
                  {kern::TokenKind::Star, "*"},
                  {kern::TokenKind::Slash, "/"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "arithmetic operators are recognized");
    check_tokens("= == != < <= > >= === !==",
                 {{kern::TokenKind::Equal, "="},
                  {kern::TokenKind::EqualEqual, "=="},
                  {kern::TokenKind::BangEqual, "!="},
                  {kern::TokenKind::Less, "<"},
                  {kern::TokenKind::LessEqual, "<="},
                  {kern::TokenKind::Greater, ">"},
                  {kern::TokenKind::GreaterEqual, ">="},
                  {kern::TokenKind::EqualEqual, "=="},
                  {kern::TokenKind::Equal, "="},
                  {kern::TokenKind::BangEqual, "!="},
                  {kern::TokenKind::Equal, "="},
                  {kern::TokenKind::EndOfFile, ""}},
                 "comparison operators use maximal munch");
    check_tokens("!!= && ||",
                 {{kern::TokenKind::Bang, "!"},
                  {kern::TokenKind::BangEqual, "!="},
                  {kern::TokenKind::AmpAmp, "&&"},
                  {kern::TokenKind::PipePipe, "||"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "logical operators are distinct from inequality");
}

void test_punctuation() {
    check_tokens("( ) { } ; ,",
                 {{kern::TokenKind::LeftParen, "("},
                  {kern::TokenKind::RightParen, ")"},
                  {kern::TokenKind::LeftBrace, "{"},
                  {kern::TokenKind::RightBrace, "}"},
                  {kern::TokenKind::Semicolon, ";"},
                  {kern::TokenKind::Comma, ","},
                  {kern::TokenKind::EndOfFile, ""}},
                 "punctuation is recognized");
}

void test_comments() {
    check_tokens("int // comment + 123\nreturn",
                 {{kern::TokenKind::KwInt, "int"},
                  {kern::TokenKind::KwReturn, "return"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "single-line comments are skipped");
    check_tokens("if /* first line\n second /* still comment */ else",
                 {{kern::TokenKind::KwIf, "if"},
                  {kern::TokenKind::KwElse, "else"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "multiline block comments are skipped without nesting");
    check_tokens("/ /**/ //",
                 {{kern::TokenKind::Slash, "/"},
                  {kern::TokenKind::EndOfFile, ""}},
                 "comment delimiters do not consume division tokens");
}

void test_errors() {
    check_error("int /* missing\n", 1, 5, "unterminated block comment",
                "unterminated comments point to their opening delimiter");
    check_error("int @", 1, 5, "unsupported character '@'",
                "unsupported characters produce a located diagnostic");
    check_error("x & y", 1, 3, "expected '&' after '&'", "a single ampersand is rejected");
    check_error("x | y", 1, 3, "expected '|' after '|'", "a single pipe is rejected");
}

void test_locations() {
    const std::string source = "int main() {\n  return 42;\n}";
    kern::Lexer lexer(source);
    const auto result = lexer.tokenize();
    const auto* tokens = std::get_if<std::vector<kern::Token>>(&result);
    check(tokens != nullptr && tokens->size() == 10, "sample program token count");
    if (tokens != nullptr && tokens->size() == 10) {
        check_location((*tokens)[0], 0, 1, 1, "first token location");
        check_location((*tokens)[5], 15, 2, 3, "token indentation updates columns");
        check_location((*tokens)[6], 22, 2, 10, "integer token location");
        check_location((*tokens)[8], 26, 3, 1, "closing brace location");
        check_location((*tokens)[9], 27, 3, 2, "EOF follows the final byte");
    }
}

void test_line_endings() {
    const std::string source = "a\r\nb\rc\nd\n";
    kern::Lexer lexer(source);
    const auto result = lexer.tokenize();
    const auto* tokens = std::get_if<std::vector<kern::Token>>(&result);
    check(tokens != nullptr && tokens->size() == 5, "line-ending token count");
    if (tokens != nullptr && tokens->size() == 5) {
        check_location((*tokens)[0], 0, 1, 1, "LF test initial location");
        check_location((*tokens)[1], 3, 2, 1, "CRLF counts as one line ending");
        check_location((*tokens)[2], 5, 3, 1, "standalone CR starts a new line");
        check_location((*tokens)[3], 7, 4, 1, "standalone LF starts a new line");
        check_location((*tokens)[4], 9, 5, 1, "EOF location after final newline");
    }
}

void test_eof_without_newline() {
    const std::string source = "int";
    kern::Lexer lexer(source);
    const auto result = lexer.tokenize();
    const auto* tokens = std::get_if<std::vector<kern::Token>>(&result);
    check(tokens != nullptr && tokens->size() == 2, "EOF follows an unterminated line");
    if (tokens != nullptr && tokens->size() == 2) {
        check_location(tokens->back(), 3, 1, 4, "EOF byte offset and column are correct");
        check(tokens->back().lexeme.empty(), "EOF has an empty lexeme");
    }
}

}  // namespace

int main() {
    test_empty_and_whitespace();
    test_keywords_and_identifiers();
    test_integers_and_operators();
    test_punctuation();
    test_comments();
    test_errors();
    test_locations();
    test_line_endings();
    test_eof_without_newline();

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
