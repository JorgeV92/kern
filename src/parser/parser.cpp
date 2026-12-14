#include "kern/parser/parser.hpp"

#include <memory>
#include <string>
#include <utility>

namespace kern {
namespace {

[[nodiscard]] bool is_expression_operator(TokenKind kind) {
    switch (kind) {
        case TokenKind::Equal:
        case TokenKind::Plus:
        case TokenKind::Minus:
        case TokenKind::Star:
        case TokenKind::Slash:
        case TokenKind::EqualEqual:
        case TokenKind::BangEqual:
        case TokenKind::Less:
        case TokenKind::LessEqual:
        case TokenKind::Greater:
        case TokenKind::GreaterEqual:
            return true;
        default:
            return false;
    }
}

}  // namespace

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {
    if (tokens_.empty()) {
        return;
    }

    const Token& last = tokens_.back();
    if (last.kind == TokenKind::EndOfFile) {
        eof_token_ = last;
    } else {
        eof_token_.location = {last.location.offset + last.lexeme.size(),
                               last.location.line,
                               last.location.column + last.lexeme.size()};
    }
}

ParseResult Parser::parse_expression() {
    ParseResult expression = parse_assignment();
    if (std::holds_alternative<ParseError>(expression)) {
        return expression;
    }

    if (!at_end()) {
        return ParseError{peek().location,
                          std::string("unexpected token '") + std::string(peek().lexeme)
                              + "' after expression"};
    }

    return expression;
}

ParseResult Parser::parse_assignment() {
    ParseResult left = parse_equality();
    if (std::holds_alternative<ParseError>(left) || !match(TokenKind::Equal)) {
        return left;
    }

    const SourceLocation equal_location = previous().location;
    const auto* target = dynamic_cast<const IdentifierExpr*>(std::get<ExprPtr>(left).get());
    if (target == nullptr) {
        return ParseError{equal_location, "expected an identifier as assignment target"};
    }

    ParseResult right = parse_assignment();
    if (std::holds_alternative<ParseError>(right)) {
        return right;
    }
    return ExprPtr(std::make_unique<AssignmentExpr>(
        *target, equal_location, std::move(std::get<ExprPtr>(right))));
}

ParseResult Parser::parse_equality() {
    ParseResult left = parse_comparison();
    if (std::holds_alternative<ParseError>(left)) {
        return left;
    }

    ExprPtr left_expression = std::move(std::get<ExprPtr>(left));
    while (check(TokenKind::EqualEqual) || check(TokenKind::BangEqual)) {
        const Token operator_token = advance();
        const BinaryOperator op = operator_token.kind == TokenKind::EqualEqual
                                      ? BinaryOperator::Equal
                                      : BinaryOperator::NotEqual;
        ParseResult right = parse_comparison();
        if (std::holds_alternative<ParseError>(right)) {
            return right;
        }
        left_expression = std::make_unique<BinaryExpr>(
            op, operator_token.location, std::move(left_expression),
            std::move(std::get<ExprPtr>(right)));
    }

    return left_expression;
}

ParseResult Parser::parse_comparison() {
    ParseResult left = parse_term();
    if (std::holds_alternative<ParseError>(left)) {
        return left;
    }

    ExprPtr left_expression = std::move(std::get<ExprPtr>(left));
    while (check(TokenKind::Less) || check(TokenKind::LessEqual)
           || check(TokenKind::Greater) || check(TokenKind::GreaterEqual)) {
        const Token operator_token = advance();
        BinaryOperator op = BinaryOperator::Less;
        switch (operator_token.kind) {
            case TokenKind::Less:
                op = BinaryOperator::Less;
                break;
            case TokenKind::LessEqual:
                op = BinaryOperator::LessEqual;
                break;
            case TokenKind::Greater:
                op = BinaryOperator::Greater;
                break;
            case TokenKind::GreaterEqual:
                op = BinaryOperator::GreaterEqual;
                break;
            default:
                break;
        }

        ParseResult right = parse_term();
        if (std::holds_alternative<ParseError>(right)) {
            return right;
        }
        left_expression = std::make_unique<BinaryExpr>(
            op, operator_token.location, std::move(left_expression),
            std::move(std::get<ExprPtr>(right)));
    }

    return left_expression;
}

ParseResult Parser::parse_term() {
    ParseResult left = parse_factor();
    if (std::holds_alternative<ParseError>(left)) {
        return left;
    }

    ExprPtr left_expression = std::move(std::get<ExprPtr>(left));
    while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
        const Token operator_token = advance();
        const BinaryOperator op = operator_token.kind == TokenKind::Plus
                                      ? BinaryOperator::Add
                                      : BinaryOperator::Subtract;
        ParseResult right = parse_factor();
        if (std::holds_alternative<ParseError>(right)) {
            return right;
        }
        left_expression = std::make_unique<BinaryExpr>(
            op, operator_token.location, std::move(left_expression),
            std::move(std::get<ExprPtr>(right)));
    }

    return left_expression;
}

ParseResult Parser::parse_factor() {
    ParseResult left = parse_unary();
    if (std::holds_alternative<ParseError>(left)) {
        return left;
    }

    ExprPtr left_expression = std::move(std::get<ExprPtr>(left));
    while (check(TokenKind::Star) || check(TokenKind::Slash)) {
        const Token operator_token = advance();
        const BinaryOperator op = operator_token.kind == TokenKind::Star
                                      ? BinaryOperator::Multiply
                                      : BinaryOperator::Divide;
        ParseResult right = parse_unary();
        if (std::holds_alternative<ParseError>(right)) {
            return right;
        }
        left_expression = std::make_unique<BinaryExpr>(
            op, operator_token.location, std::move(left_expression),
            std::move(std::get<ExprPtr>(right)));
    }

    return left_expression;
}

ParseResult Parser::parse_unary() {
    UnaryOperator unary_operator = UnaryOperator::Plus;
    if (match(TokenKind::Plus)) {
        unary_operator = UnaryOperator::Plus;
    } else if (match(TokenKind::Minus)) {
        unary_operator = UnaryOperator::Negate;
    } else {
        return parse_primary();
    }

    const Token operator_token = previous();
    ParseResult operand = parse_unary();
    if (std::holds_alternative<ParseError>(operand)) {
        return operand;
    }

    return ExprPtr(std::make_unique<UnaryExpr>(unary_operator,
                                               operator_token.location,
                                               std::move(std::get<ExprPtr>(operand))));
}

ParseResult Parser::parse_primary() {
    if (match(TokenKind::IntegerLiteral)) {
        const Token literal = previous();
        return ExprPtr(std::make_unique<IntegerLiteralExpr>(literal.location, literal.lexeme));
    }

    if (match(TokenKind::Identifier)) {
        const Token identifier = previous();
        if (match(TokenKind::LeftParen)) {
            return parse_call(identifier);
        }
        return ExprPtr(std::make_unique<IdentifierExpr>(identifier.location, identifier.lexeme));
    }

    if (match(TokenKind::LeftParen)) {
        ParseResult expression = parse_assignment();
        if (std::holds_alternative<ParseError>(expression)) {
            return expression;
        }
        if (!match(TokenKind::RightParen)) {
            return ParseError{peek().location, "expected ')' to close expression"};
        }
        return expression;
    }

    if (current_ > 0 && is_expression_operator(previous().kind)) {
        return ParseError{peek().location,
                          std::string("expected expression after '")
                              + std::string(previous().lexeme) + "'"};
    }

    if (at_end()) {
        return ParseError{peek().location, "expected expression"};
    }

    return ParseError{peek().location,
                      std::string("unexpected token '") + std::string(peek().lexeme)
                          + "'; expected expression"};
}

ParseResult Parser::parse_call(const Token& callee) {
    std::vector<ExprPtr> arguments;
    if (!check(TokenKind::RightParen)) {
        do {
            ParseResult argument = parse_assignment();
            if (const auto* error = std::get_if<ParseError>(&argument)) {
                return *error;
            }
            arguments.push_back(std::move(std::get<ExprPtr>(argument)));
        } while (match(TokenKind::Comma));
    }
    if (!match(TokenKind::RightParen)) {
        return ParseError{peek().location, "expected ')' after function arguments"};
    }
    return ExprPtr(std::make_unique<CallExpr>(callee.location, callee.lexeme,
                                               std::move(arguments)));
}

const Token& Parser::peek() const {
    if (current_ >= tokens_.size()) {
        return eof_token_;
    }
    return tokens_[current_];
}

const Token& Parser::previous() const {
    return tokens_[current_ - 1];
}

const Token& Parser::advance() {
    const Token& token = peek();
    if (current_ < tokens_.size()) {
        ++current_;
    }
    return token;
}

bool Parser::at_end() const {
    return check(TokenKind::EndOfFile);
}

bool Parser::check(TokenKind kind) const {
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (!check(kind)) {
        return false;
    }

    advance();
    return true;
}

}  // namespace kern
