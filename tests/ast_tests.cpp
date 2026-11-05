#include "kern/ast/expression.hpp"

#include <iostream>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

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

void test_literal() {
    const kern::SourceLocation location{4, 2, 3};
    kern::ExprPtr expression =
        std::make_unique<kern::IntegerLiteralExpr>(location, "42");
    const auto* literal = dynamic_cast<const kern::IntegerLiteralExpr*>(expression.get());

    check(literal != nullptr, "literal retains its concrete polymorphic type");
    check(literal->lexeme == "42", "literal retains its original lexeme");
    check(literal->location.offset == 4 && literal->location.line == 2
              && literal->location.column == 3,
          "literal retains its source location");
}

void test_unary_ownership() {
    const kern::SourceLocation operator_location{0, 1, 1};
    auto operand = std::make_unique<kern::IntegerLiteralExpr>(
        kern::SourceLocation{1, 1, 2}, "5");
    const kern::Expr* operand_address = operand.get();
    auto expression = std::make_unique<kern::UnaryExpr>(
        kern::UnaryOperator::Negate, operator_location, std::move(operand));

    check(operand == nullptr, "unary construction transfers operand ownership");
    check(expression->operand.get() == operand_address,
          "unary node owns the original operand allocation");
    check(expression->op == kern::UnaryOperator::Negate,
          "unary node retains its type-safe operator");
    check(expression->location.offset == 0 && expression->location.column == 1,
          "unary expression starts at its operator");
}

void test_binary_ownership_and_locations() {
    auto left = std::make_unique<kern::IntegerLiteralExpr>(
        kern::SourceLocation{0, 1, 1}, "2");
    auto right = std::make_unique<kern::IntegerLiteralExpr>(
        kern::SourceLocation{4, 1, 5}, "3");
    const kern::Expr* left_address = left.get();
    const kern::Expr* right_address = right.get();
    const kern::SourceLocation operator_location{2, 1, 3};

    const kern::BinaryExpr expression(kern::BinaryOperator::Multiply,
                                      operator_location,
                                      std::move(left),
                                      std::move(right));
    check(left == nullptr && right == nullptr,
          "binary construction transfers both child owners");
    check(expression.left.get() == left_address && expression.right.get() == right_address,
          "binary node owns both original child allocations");
    check(expression.location.offset == 0 && expression.location.column == 1,
          "binary expression starts at its left operand");
    check(expression.operator_location.offset == 2
              && expression.operator_location.column == 3,
          "binary node separately retains its operator location");
}

}  // namespace

int main() {
    static_assert(!std::is_copy_constructible_v<kern::Expr>);
    static_assert(!std::is_copy_constructible_v<kern::IntegerLiteralExpr>);
    static_assert(!std::is_copy_constructible_v<kern::UnaryExpr>);
    static_assert(!std::is_copy_constructible_v<kern::BinaryExpr>);
    static_assert(std::has_virtual_destructor_v<kern::Expr>);

    test_literal();
    test_unary_ownership();
    test_binary_ownership_and_locations();

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
