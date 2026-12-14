#include "kern/lexer/token.hpp"

namespace kern {

std::string_view token_kind_name(TokenKind kind) {
    switch (kind) {
        case TokenKind::Identifier:
            return "Identifier";
        case TokenKind::IntegerLiteral:
            return "IntegerLiteral";
        case TokenKind::KwInt:
            return "KwInt";
        case TokenKind::KwReturn:
            return "KwReturn";
        case TokenKind::KwIf:
            return "KwIf";
        case TokenKind::KwElse:
            return "KwElse";
        case TokenKind::KwWhile:
            return "KwWhile";
        case TokenKind::Plus:
            return "Plus";
        case TokenKind::Minus:
            return "Minus";
        case TokenKind::Star:
            return "Star";
        case TokenKind::Slash:
            return "Slash";
        case TokenKind::Equal:
            return "Equal";
        case TokenKind::EqualEqual:
            return "EqualEqual";
        case TokenKind::Bang:
            return "Bang";
        case TokenKind::BangEqual:
            return "BangEqual";
        case TokenKind::AmpAmp:
            return "AmpAmp";
        case TokenKind::PipePipe:
            return "PipePipe";
        case TokenKind::Less:
            return "Less";
        case TokenKind::LessEqual:
            return "LessEqual";
        case TokenKind::Greater:
            return "Greater";
        case TokenKind::GreaterEqual:
            return "GreaterEqual";
        case TokenKind::LeftParen:
            return "LeftParen";
        case TokenKind::RightParen:
            return "RightParen";
        case TokenKind::LeftBrace:
            return "LeftBrace";
        case TokenKind::RightBrace:
            return "RightBrace";
        case TokenKind::Semicolon:
            return "Semicolon";
        case TokenKind::Comma:
            return "Comma";
        case TokenKind::EndOfFile:
            return "EndOfFile";
    }

    return "Unknown";
}

}  // namespace kern
