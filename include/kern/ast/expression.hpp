#pragma once

#include "kern/lexer/token.hpp"

#include <memory>
#include <string_view>
#include <utility>

namespace kern {

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Expr {
    explicit Expr(SourceLocation source_location) : location(source_location) {}
    virtual ~Expr() = default;

    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;
    Expr(Expr&&) = delete;
    Expr& operator=(Expr&&) = delete;

    SourceLocation location;
};

struct IntegerLiteralExpr final : Expr {
    IntegerLiteralExpr(SourceLocation source_location, std::string_view text)
        : Expr(source_location), lexeme(text) {}

    std::string_view lexeme;
};

struct IdentifierExpr final : Expr {
    IdentifierExpr(SourceLocation source_location, std::string_view identifier)
        : Expr(source_location), name(identifier) {}

    std::string_view name;
};

struct AssignmentExpr final : Expr {
    AssignmentExpr(const IdentifierExpr& target, SourceLocation equal_location, ExprPtr rhs)
        : Expr(target.location), name(target.name), operator_location(equal_location),
          value(std::move(rhs)) {}

    std::string_view name;
    SourceLocation operator_location;
    ExprPtr value;
};

enum class UnaryOperator {
    Plus,
    Negate,
};

struct UnaryExpr final : Expr {
    UnaryExpr(UnaryOperator unary_operator,
              SourceLocation source_operator_location,
              ExprPtr operand_expression)
        : Expr(source_operator_location),
          op(unary_operator),
          operator_location(source_operator_location),
          operand(std::move(operand_expression)) {}

    UnaryOperator op;
    SourceLocation operator_location;
    ExprPtr operand;
};

enum class BinaryOperator {
    Add,
    Subtract,
    Multiply,
    Divide,
    Equal,
    NotEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
};

struct BinaryExpr final : Expr {
    BinaryExpr(BinaryOperator binary_operator,
               SourceLocation source_operator_location,
               ExprPtr left_expression,
               ExprPtr right_expression)
        : Expr(left_expression->location),
          op(binary_operator),
          operator_location(source_operator_location),
          left(std::move(left_expression)),
          right(std::move(right_expression)) {}

    BinaryOperator op;
    SourceLocation operator_location;
    ExprPtr left;
    ExprPtr right;
};

}  // namespace kern
