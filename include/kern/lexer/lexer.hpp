#pragma once

#include "kern/lexer/token.hpp"

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace kern {

struct LexicalError {
    SourceLocation location;
    std::string message;
};

using LexResult = std::variant<std::vector<Token>, LexicalError>;

class Lexer {
public:
    explicit Lexer(std::string_view source);

    [[nodiscard]] LexResult tokenize();

private:
    [[nodiscard]] bool is_at_end(std::size_t lookahead = 0) const;
    [[nodiscard]] char peek(std::size_t lookahead = 0) const;
    char advance();
    bool match(char expected);

    [[nodiscard]] Token make_token(TokenKind kind, SourceLocation start) const;
    Token scan_identifier(SourceLocation start);
    Token scan_integer(SourceLocation start);
    void skip_line_comment();
    bool skip_block_comment();

    std::string_view source_;
    SourceLocation location_;
};

}  // namespace kern
