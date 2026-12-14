#include "kern/lexer/lexer.hpp"

#include <string>

namespace kern {
namespace {

[[nodiscard]] bool is_digit(char character) {
    return character >= '0' && character <= '9';
}

[[nodiscard]] bool is_identifier_start(char character) {
    return (character >= 'a' && character <= 'z')
           || (character >= 'A' && character <= 'Z') || character == '_';
}

[[nodiscard]] bool is_identifier_continue(char character) {
    return is_identifier_start(character) || is_digit(character);
}

[[nodiscard]] std::string unsupported_character_message(char character) {
    const auto byte = static_cast<unsigned char>(character);
    if (byte < 0x20U || byte >= 0x7fU) {
        return "unsupported byte " + std::to_string(static_cast<unsigned int>(byte));
    }
    if (character == '\'') {
        return "unsupported character \"'\"";
    }

    return std::string("unsupported character '") + character + "'";
}

}  // namespace

Lexer::Lexer(std::string_view source) : source_(source) {}

LexResult Lexer::tokenize() {
    std::vector<Token> tokens;

    while (!is_at_end()) {
        const SourceLocation start = location_;
        const char current = advance();

        switch (current) {
            case ' ':
            case '\t':
            case '\v':
            case '\f':
            case '\n':
            case '\r':
                break;
            case '(':
                tokens.push_back(make_token(TokenKind::LeftParen, start));
                break;
            case ')':
                tokens.push_back(make_token(TokenKind::RightParen, start));
                break;
            case '{':
                tokens.push_back(make_token(TokenKind::LeftBrace, start));
                break;
            case '}':
                tokens.push_back(make_token(TokenKind::RightBrace, start));
                break;
            case ';':
                tokens.push_back(make_token(TokenKind::Semicolon, start));
                break;
            case ',':
                tokens.push_back(make_token(TokenKind::Comma, start));
                break;
            case '+':
                tokens.push_back(make_token(TokenKind::Plus, start));
                break;
            case '-':
                tokens.push_back(make_token(TokenKind::Minus, start));
                break;
            case '*':
                tokens.push_back(make_token(TokenKind::Star, start));
                break;
            case '=':
                tokens.push_back(make_token(
                    match('=') ? TokenKind::EqualEqual : TokenKind::Equal, start));
                break;
            case '!':
                tokens.push_back(make_token(
                    match('=') ? TokenKind::BangEqual : TokenKind::Bang, start));
                break;
            case '&':
                if (!match('&')) {
                    return LexicalError{start, "expected '&' after '&'"};
                }
                tokens.push_back(make_token(TokenKind::AmpAmp, start));
                break;
            case '|':
                if (!match('|')) {
                    return LexicalError{start, "expected '|' after '|'"};
                }
                tokens.push_back(make_token(TokenKind::PipePipe, start));
                break;
            case '<':
                tokens.push_back(make_token(
                    match('=') ? TokenKind::LessEqual : TokenKind::Less, start));
                break;
            case '>':
                tokens.push_back(make_token(
                    match('=') ? TokenKind::GreaterEqual : TokenKind::Greater, start));
                break;
            case '/':
                if (match('/')) {
                    skip_line_comment();
                } else if (match('*')) {
                    if (!skip_block_comment()) {
                        return LexicalError{start, "unterminated block comment"};
                    }
                } else {
                    tokens.push_back(make_token(TokenKind::Slash, start));
                }
                break;
            default:
                if (is_identifier_start(current)) {
                    tokens.push_back(scan_identifier(start));
                } else if (is_digit(current)) {
                    tokens.push_back(scan_integer(start));
                } else {
                    return LexicalError{start, unsupported_character_message(current)};
                }
                break;
        }
    }

    tokens.push_back(make_token(TokenKind::EndOfFile, location_));
    return tokens;
}

bool Lexer::is_at_end(std::size_t lookahead) const {
    return location_.offset + lookahead >= source_.size();
}

char Lexer::peek(std::size_t lookahead) const {
    if (is_at_end(lookahead)) {
        return '\0';
    }
    return source_[location_.offset + lookahead];
}

char Lexer::advance() {
    const char current = source_[location_.offset++];

    if (current == '\r') {
        if (peek() == '\n') {
            ++location_.offset;
        }
        ++location_.line;
        location_.column = 1;
    } else if (current == '\n') {
        ++location_.line;
        location_.column = 1;
    } else {
        ++location_.column;
    }

    return current;
}

bool Lexer::match(char expected) {
    if (is_at_end() || peek() != expected) {
        return false;
    }

    advance();
    return true;
}

Token Lexer::make_token(TokenKind kind, SourceLocation start) const {
    return {kind, source_.substr(start.offset, location_.offset - start.offset), start};
}

Token Lexer::scan_identifier(SourceLocation start) {
    while (is_identifier_continue(peek())) {
        advance();
    }

    const std::string_view lexeme =
        source_.substr(start.offset, location_.offset - start.offset);
    TokenKind kind = TokenKind::Identifier;
    if (lexeme == "int") {
        kind = TokenKind::KwInt;
    } else if (lexeme == "return") {
        kind = TokenKind::KwReturn;
    } else if (lexeme == "if") {
        kind = TokenKind::KwIf;
    } else if (lexeme == "else") {
        kind = TokenKind::KwElse;
    } else if (lexeme == "while") {
        kind = TokenKind::KwWhile;
    }

    return {kind, lexeme, start};
}

Token Lexer::scan_integer(SourceLocation start) {
    while (is_digit(peek())) {
        advance();
    }
    return make_token(TokenKind::IntegerLiteral, start);
}

void Lexer::skip_line_comment() {
    while (!is_at_end() && peek() != '\n' && peek() != '\r') {
        advance();
    }
}

bool Lexer::skip_block_comment() {
    while (!is_at_end()) {
        if (peek() == '*' && peek(1) == '/') {
            advance();
            advance();
            return true;
        }
        advance();
    }

    return false;
}

}  // namespace kern
