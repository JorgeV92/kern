#include "kern/ast/expression.hpp"
#include "kern/ast/printer.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <string_view>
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

kern::ExprPtr literal(std::string_view lexeme) {
    return std::make_unique<kern::IntegerLiteralExpr>(kern::SourceLocation{}, lexeme);
}

kern::ExprPtr unary(kern::UnaryOperator op, kern::ExprPtr operand) {
    return std::make_unique<kern::UnaryExpr>(op, kern::SourceLocation{}, std::move(operand));
}

kern::ExprPtr binary(kern::BinaryOperator op, kern::ExprPtr left, kern::ExprPtr right) {
    return std::make_unique<kern::BinaryExpr>(op, kern::SourceLocation{}, std::move(left),
                                              std::move(right));
}

void check_print(const kern::Expr& expression,
                 std::string_view expected,
                 std::string_view description) {
    check(kern::print_expression(expression) == expected, description);
}

void test_literals_and_unary_expressions() {
    const kern::ExprPtr number = literal("42");
    check_print(*number, "42", "literal printing preserves its lexeme");

    const kern::ExprPtr negative = unary(kern::UnaryOperator::Negate, literal("5"));
    check_print(*negative, "(- 5)", "unary negation uses prefix notation");

    const kern::ExprPtr positive = unary(kern::UnaryOperator::Plus, literal("5"));
    check_print(*positive, "(+ 5)", "unary plus uses prefix notation");
}

void test_binary_operator_symbols() {
    struct TestCase {
        kern::BinaryOperator op;
        std::string_view expected;
    };
    const TestCase cases[] = {
        {kern::BinaryOperator::Add, "(+ 1 2)"},
        {kern::BinaryOperator::Subtract, "(- 1 2)"},
        {kern::BinaryOperator::Multiply, "(* 1 2)"},
        {kern::BinaryOperator::Divide, "(/ 1 2)"},
        {kern::BinaryOperator::Equal, "(== 1 2)"},
        {kern::BinaryOperator::NotEqual, "(!= 1 2)"},
        {kern::BinaryOperator::Less, "(< 1 2)"},
        {kern::BinaryOperator::LessEqual, "(<= 1 2)"},
        {kern::BinaryOperator::Greater, "(> 1 2)"},
        {kern::BinaryOperator::GreaterEqual, "(>= 1 2)"},
    };

    for (const auto& test_case : cases) {
        const kern::ExprPtr expression =
            binary(test_case.op, literal("1"), literal("2"));
        check_print(*expression, test_case.expected, "binary operator prints its C symbol");
    }
}

void test_nested_expressions() {
    const kern::ExprPtr arithmetic =
        binary(kern::BinaryOperator::Add, literal("1"),
               binary(kern::BinaryOperator::Multiply, literal("2"), literal("3")));
    check_print(*arithmetic, "(+ 1 (* 2 3))", "nested arithmetic preserves tree structure");

    const kern::ExprPtr negated = unary(
        kern::UnaryOperator::Negate,
        binary(kern::BinaryOperator::Add, literal("1"), literal("2")));
    check_print(*negated, "(- (+ 1 2))", "unary printing recurses into binary operands");

    const kern::ExprPtr equality =
        binary(kern::BinaryOperator::Equal, literal("5"),
               binary(kern::BinaryOperator::Add, literal("3"), literal("2")));
    check_print(*equality, "(== 5 (+ 3 2))", "comparison printing is deterministic");
}

}  // namespace

int main() {
    test_literals_and_unary_expressions();
    test_binary_operator_symbols();
    test_nested_expressions();

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
