#include "kern/parser/parser.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace kern {
namespace {

struct BinaryInfo {
    BinaryOperator op;
    int precedence;
};

[[nodiscard]] std::optional<BinaryInfo> binary_operator(TokenKind kind) {
    switch (kind) {
        case TokenKind::PipePipe:
            return BinaryInfo{BinaryOperator::LogicalOr, 1};
        case TokenKind::AmpAmp:
            return BinaryInfo{BinaryOperator::LogicalAnd, 2};
        case TokenKind::EqualEqual:
            return BinaryInfo{BinaryOperator::Equal, 3};
        case TokenKind::BangEqual:
            return BinaryInfo{BinaryOperator::NotEqual, 3};
        case TokenKind::Less:
            return BinaryInfo{BinaryOperator::Less, 4};
        case TokenKind::LessEqual:
            return BinaryInfo{BinaryOperator::LessEqual, 4};
        case TokenKind::Greater:
            return BinaryInfo{BinaryOperator::Greater, 4};
        case TokenKind::GreaterEqual:
            return BinaryInfo{BinaryOperator::GreaterEqual, 4};
        case TokenKind::Plus:
            return BinaryInfo{BinaryOperator::Add, 5};
        case TokenKind::Minus:
            return BinaryInfo{BinaryOperator::Subtract, 5};
        case TokenKind::Star:
            return BinaryInfo{BinaryOperator::Multiply, 6};
        case TokenKind::Slash:
            return BinaryInfo{BinaryOperator::Divide, 6};
        default:
            return std::nullopt;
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

ParseResult Parser::parse_assignment(std::size_t depth) {
    if (depth == 0) {
        binary_count_ = 0;
    }
    ParseResult left = parse_binary(1, depth);
    if (std::holds_alternative<ParseError>(left) || !match(TokenKind::Equal)) {
        return left;
    }

    const SourceLocation equal_location = previous().location;
    const auto* target = dynamic_cast<const IdentifierExpr*>(std::get<ExprPtr>(left).get());
    if (target == nullptr) {
        return ParseError{equal_location, "expected an identifier as assignment target"};
    }

    ParseResult right = parse_assignment(depth + 1);
    if (std::holds_alternative<ParseError>(right)) {
        return right;
    }
    return ExprPtr(std::make_unique<AssignmentExpr>(
        *target, equal_location, std::move(std::get<ExprPtr>(right))));
}

ParseResult Parser::parse_binary(int min_precedence, std::size_t depth) {
    ParseResult left = parse_unary(depth);
    if (std::holds_alternative<ParseError>(left)) {
        return left;
    }

    ExprPtr expression = std::move(std::get<ExprPtr>(left));
    while (const auto info = binary_operator(peek().kind)) {
        if (info->precedence < min_precedence) {
            break;
        }
        // Flat chains parse iteratively but printing and destroying the tree recurse.
        if (++binary_count_ > max_binary_operators) {
            return ParseError{peek().location, "too many binary operators in expression"};
        }
        const SourceLocation location = advance().location;
        // Only tighter operators belong to the right operand. Peers group left.
        ParseResult right = parse_binary(info->precedence + 1, depth + 1);
        if (std::holds_alternative<ParseError>(right)) {
            return right;
        }
        expression = std::make_unique<BinaryExpr>(
            info->op, location, std::move(expression), std::move(std::get<ExprPtr>(right)));
    }
    return expression;
}

ParseResult Parser::parse_unary(std::size_t depth) {
    if (depth > max_nesting) {
        return ParseError{peek().location, "expression nesting limit exceeded"};
    }
    UnaryOperator unary_operator = UnaryOperator::Plus;
    if (match(TokenKind::Plus)) {
        unary_operator = UnaryOperator::Plus;
    } else if (match(TokenKind::Minus)) {
        unary_operator = UnaryOperator::Negate;
    } else if (match(TokenKind::Bang)) {
        unary_operator = UnaryOperator::LogicalNot;
    } else {
        return parse_primary(depth);
    }

    const Token operator_token = previous();
    ParseResult operand = parse_unary(depth + 1);
    if (std::holds_alternative<ParseError>(operand)) {
        return operand;
    }

    return ExprPtr(std::make_unique<UnaryExpr>(unary_operator,
                                               operator_token.location,
                                               std::move(std::get<ExprPtr>(operand))));
}

ParseResult Parser::parse_primary(std::size_t depth) {
    if (match(TokenKind::IntegerLiteral)) {
        const Token literal = previous();
        return ExprPtr(std::make_unique<IntegerLiteralExpr>(literal.location, literal.lexeme));
    }

    if (match(TokenKind::Identifier)) {
        const Token identifier = previous();
        if (match(TokenKind::LeftParen)) {
            return parse_call(identifier, depth);
        }
        return ExprPtr(std::make_unique<IdentifierExpr>(identifier.location, identifier.lexeme));
    }

    if (match(TokenKind::LeftParen)) {
        ParseResult expression = parse_assignment(depth + 1);
        if (std::holds_alternative<ParseError>(expression)) {
            return expression;
        }
        if (!match(TokenKind::RightParen)) {
            return ParseError{peek().location, "expected ')' to close expression"};
        }
        return expression;
    }

    if (current_ > 0 && (previous().kind == TokenKind::Equal || previous().kind == TokenKind::Bang
                         || binary_operator(previous().kind))) {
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

ParseResult Parser::parse_call(const Token& callee, std::size_t depth) {
    std::vector<ExprPtr> arguments;
    if (!check(TokenKind::RightParen)) {
        do {
            ParseResult argument = parse_assignment(depth + 1);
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
