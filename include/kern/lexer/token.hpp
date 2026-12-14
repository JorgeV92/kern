#pragma once

#include <cstddef>
#include <string_view>

namespace kern {

enum class TokenKind {
    Identifier,
    IntegerLiteral,

    KwInt,
    KwReturn,
    KwIf,
    KwElse,
    KwWhile,

    Plus,
    Minus,
    Star,
    Slash,

    Equal,
    EqualEqual,
    Bang,
    BangEqual,
    AmpAmp,
    PipePipe,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,

    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,
    Semicolon,
    Comma,

    EndOfFile,
};

struct SourceLocation {
    std::size_t offset = 0;
    std::size_t line = 1;
    std::size_t column = 1;
};

struct Token {
    TokenKind kind;
    std::string_view lexeme;
    SourceLocation location;
};

[[nodiscard]] std::string_view token_kind_name(TokenKind kind);

}  // namespace kern
