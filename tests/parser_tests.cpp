#include "kern/ast/printer.hpp"
#include "kern/lexer/lexer.hpp"
#include "kern/parser/parser.hpp"

#include <iostream>
#include <memory>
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

struct ParsedExpression {
    std::string source;
    std::vector<kern::Token> tokens;
    kern::ParseResult result;
};

std::unique_ptr<ParsedExpression> parse(std::string_view input) {
    auto parsed = std::make_unique<ParsedExpression>();
    parsed->source = input;

    kern::Lexer lexer(parsed->source);
    const kern::LexResult lex_result = lexer.tokenize();
    parsed->tokens = std::get<std::vector<kern::Token>>(lex_result);

    kern::Parser parser(parsed->tokens);
    parsed->result = parser.parse_expression();
    return parsed;
}

const kern::Expr* root(const ParsedExpression& parsed, std::string_view description) {
    const auto* expression = std::get_if<kern::ExprPtr>(&parsed.result);
    check(expression != nullptr && *expression != nullptr, description);
    if (expression == nullptr) {
        return nullptr;
    }
    return expression->get();
}

const kern::IntegerLiteralExpr* expect_literal(const kern::Expr* expression,
                                               std::string_view lexeme,
                                               std::string_view description) {
    const auto* literal = dynamic_cast<const kern::IntegerLiteralExpr*>(expression);
    check(literal != nullptr, description);
    if (literal != nullptr) {
        check(literal->lexeme == lexeme, description);
    }
    return literal;
}

const kern::UnaryExpr* expect_unary(const kern::Expr* expression,
                                    kern::UnaryOperator op,
                                    std::string_view description) {
    const auto* unary = dynamic_cast<const kern::UnaryExpr*>(expression);
    check(unary != nullptr, description);
    if (unary != nullptr) {
        check(unary->op == op, description);
    }
    return unary;
}

void test_integer_literal() {
    const auto parsed = parse("42");
    const auto* literal = expect_literal(root(*parsed, "integer literal parses"), "42",
                                         "integer literal node is retained");
    if (literal != nullptr) {
        check(literal->location.offset == 0 && literal->location.column == 1,
              "integer literal location comes from its token");
    }
}

void test_parentheses() {
    const auto parsed = parse("((7))");
    const auto* literal = expect_literal(root(*parsed, "nested parentheses parse"), "7",
                                         "parentheses preserve the enclosed literal");
    if (literal != nullptr) {
        check(literal->location.offset == 2 && literal->location.column == 3,
              "parentheses do not replace the literal location");
    }
}

void test_unary_expressions() {
    const auto negative = parse("-5");
    const auto* negate = expect_unary(root(*negative, "negation parses"),
                                      kern::UnaryOperator::Negate,
                                      "minus creates a negation node");
    if (negate != nullptr) {
        expect_literal(negate->operand.get(), "5", "negation owns its operand");
        check(negate->operator_location.column == 1,
              "unary operator location comes from its token");
    }

    const auto positive = parse("+10");
    const auto* plus = expect_unary(root(*positive, "unary plus parses"),
                                    kern::UnaryOperator::Plus,
                                    "plus creates a unary node");
    if (plus != nullptr) {
        expect_literal(plus->operand.get(), "10", "unary plus owns its operand");
    }
}

void test_unary_associativity() {
    const auto parsed = parse("--5");
    const auto* outer = expect_unary(root(*parsed, "repeated unary operators parse"),
                                     kern::UnaryOperator::Negate,
                                     "outer unary minus is retained");
    if (outer == nullptr) {
        return;
    }

    const auto* inner = expect_unary(outer->operand.get(), kern::UnaryOperator::Negate,
                                     "unary operators associate to the right");
    if (inner != nullptr) {
        expect_literal(inner->operand.get(), "5", "inner unary operand is retained");
        check(inner->operator_location.column == 2,
              "nested unary operator has its own location");
    }
}

void test_parenthesized_unary() {
    const auto parsed = parse("-(+5)");
    const auto* outer = expect_unary(root(*parsed, "parenthesized unary parses"),
                                     kern::UnaryOperator::Negate,
                                     "parenthesized unary root is retained");
    if (outer != nullptr) {
        expect_unary(outer->operand.get(), kern::UnaryOperator::Plus,
                     "parentheses preserve the nested unary expression");
    }
}

const kern::BinaryExpr* expect_binary(const kern::Expr* expression,
                                      kern::BinaryOperator op,
                                      std::string_view description) {
    const auto* binary = dynamic_cast<const kern::BinaryExpr*>(expression);
    check(binary != nullptr, description);
    if (binary != nullptr) {
        check(binary->op == op, description);
    }
    return binary;
}

void test_binary_operators() {
    struct TestCase {
        std::string_view source;
        kern::BinaryOperator op;
    };
    const TestCase cases[] = {
        {"1 + 2", kern::BinaryOperator::Add},
        {"1 - 2", kern::BinaryOperator::Subtract},
        {"1 * 2", kern::BinaryOperator::Multiply},
        {"1 / 2", kern::BinaryOperator::Divide},
        {"1 == 2", kern::BinaryOperator::Equal},
        {"1 != 2", kern::BinaryOperator::NotEqual},
        {"1 < 2", kern::BinaryOperator::Less},
        {"1 <= 2", kern::BinaryOperator::LessEqual},
        {"1 > 2", kern::BinaryOperator::Greater},
        {"1 >= 2", kern::BinaryOperator::GreaterEqual},
        {"1 && 2", kern::BinaryOperator::LogicalAnd},
        {"1 || 2", kern::BinaryOperator::LogicalOr},
    };

    for (const auto& test_case : cases) {
        const auto parsed = parse(test_case.source);
        const auto* binary = expect_binary(root(*parsed, "binary expression parses"),
                                           test_case.op, "binary token maps to its operator");
        if (binary != nullptr) {
            expect_literal(binary->left.get(), "1", "binary left operand is retained");
            expect_literal(binary->right.get(), "2", "binary right operand is retained");
        }
    }
}

void test_binary_precedence() {
    const auto parsed = parse("1 + 2 * 3");
    const auto* addition = expect_binary(root(*parsed, "mixed arithmetic parses"),
                                         kern::BinaryOperator::Add,
                                         "addition is the root when multiplication is tighter");
    if (addition != nullptr) {
        expect_literal(addition->left.get(), "1", "addition left operand is retained");
        const auto* multiplication = expect_binary(addition->right.get(),
                                                   kern::BinaryOperator::Multiply,
                                                   "multiplication is nested below addition");
        if (multiplication != nullptr) {
            expect_literal(multiplication->left.get(), "2", "multiplication left operand");
            expect_literal(multiplication->right.get(), "3", "multiplication right operand");
        }
        check(addition->operator_location.column == 3,
              "binary operator location comes from its token");
    }

    const auto parenthesized = parse("(1 + 2) * 3");
    const auto* multiplication = expect_binary(root(*parenthesized, "parenthesized arithmetic parses"),
                                               kern::BinaryOperator::Multiply,
                                               "parentheses override arithmetic precedence");
    if (multiplication != nullptr) {
        expect_binary(multiplication->left.get(), kern::BinaryOperator::Add,
                      "parenthesized addition becomes the left child");
        expect_literal(multiplication->right.get(), "3", "parenthesized right operand");
    }
}

void test_left_associativity() {
    const auto subtraction = parse("10 - 3 - 2");
    const auto* outer = expect_binary(root(*subtraction, "left-associative subtraction parses"),
                                      kern::BinaryOperator::Subtract,
                                      "outer subtraction is retained");
    if (outer != nullptr) {
        expect_binary(outer->left.get(), kern::BinaryOperator::Subtract,
                      "subtraction groups to the left");
        expect_literal(outer->right.get(), "2", "final subtraction operand is retained");
    }

    const auto division = parse("8 / 2 * 2");
    const auto* multiplication = expect_binary(root(*division, "mixed multiplicative operators parse"),
                                               kern::BinaryOperator::Multiply,
                                               "multiplicative operators group left to right");
    if (multiplication != nullptr) {
        expect_binary(multiplication->left.get(), kern::BinaryOperator::Divide,
                      "division becomes the left child");
        expect_literal(multiplication->right.get(), "2", "final multiplicative operand");
    }
}

void test_comparison_and_equality_precedence() {
    const auto parsed = parse("1 < 2 == 3 < 4");
    const auto* equality = expect_binary(root(*parsed, "comparison and equality parse"),
                                         kern::BinaryOperator::Equal,
                                         "comparison binds more tightly than equality");
    if (equality != nullptr) {
        expect_binary(equality->left.get(), kern::BinaryOperator::Less,
                      "left comparison is below equality");
        expect_binary(equality->right.get(), kern::BinaryOperator::Less,
                      "right comparison is below equality");
    }

    const auto arithmetic = parse("5 == 3 + 2");
    const auto* equal = expect_binary(root(*arithmetic, "equality with arithmetic parses"),
                                      kern::BinaryOperator::Equal,
                                      "arithmetic binds more tightly than equality");
    if (equal != nullptr) {
        expect_binary(equal->right.get(), kern::BinaryOperator::Add,
                      "addition is nested below equality");
    }
}

void test_unary_precedence() {
    const auto parsed = parse("-(2 + 3)");
    const auto* unary = expect_unary(root(*parsed, "unary with binary operand parses"),
                                     kern::UnaryOperator::Negate,
                                     "unary operator remains the root");
    if (unary != nullptr) {
        expect_binary(unary->operand.get(), kern::BinaryOperator::Add,
                      "parenthesized addition is the unary operand");
    }
}

void expect_error(std::string_view input,
                  std::string_view message,
                  std::size_t line,
                  std::size_t column,
                  std::string_view description) {
    const auto parsed = parse(input);
    const auto* error = std::get_if<kern::ParseError>(&parsed->result);
    check(error != nullptr, description);
    if (error == nullptr) {
        return;
    }

    check(error->message.find(message) != std::string::npos, description);
    check(error->location.line == line && error->location.column == column, description);
}

void test_missing_operands() {
    expect_error("", "expected expression", 1, 1, "empty input requires an expression");
    expect_error("1 +", "expected expression after '+'", 1, 4,
                 "missing binary operand names the preceding operator");
    expect_error("-", "expected expression after '-'", 1, 2,
                 "missing unary operand names the preceding operator");
    expect_error("1 + * 2", "expected expression after '+'", 1, 5,
                 "consecutive binary operators are rejected");
}

void test_parenthesis_errors() {
    expect_error("(1 + 2", "expected ')' to close expression", 1, 7,
                 "unclosed parentheses point to EOF");
    expect_error(")", "unexpected token ')'", 1, 1,
                 "unexpected closing parenthesis is rejected");
    expect_error("1 + 2)", "unexpected token ')' after expression", 1, 6,
                 "extra closing parenthesis is not ignored");
}

void expect_expression(std::string_view input, std::string_view expected) {
    const auto parsed = parse(input);
    if (const auto* expression = root(*parsed, input)) {
        check(kern::print_expression(*expression) == expected, input);
    }
}

void test_identifiers_and_assignments() {
    expect_expression("value + 1", "(+ value 1)");
    expect_expression("a = b = c == 2", "(= a (= b (== c 2)))");
    expect_expression("((a)) = (b = 3) + 1", "(= a (+ (= b 3) 1))");

    const auto parsed = parse("\n  sum = _x2");
    const auto* assignment = dynamic_cast<const kern::AssignmentExpr*>(
        root(*parsed, "assignment parses"));
    check(assignment != nullptr, "assignment has its own node");
    if (assignment != nullptr) {
        check(assignment->name == "sum" && assignment->location.line == 2
                  && assignment->location.column == 3 && assignment->operator_location.column == 7,
              "assignment retains target and equals locations");
        const auto* value = dynamic_cast<const kern::IdentifierExpr*>(assignment->value.get());
        check(value != nullptr && value->name == "_x2" && value->location.column == 9,
              "identifier retains its name and location");
    }
}

void test_logical_expressions() {
    expect_expression("ok = !x || a && b != 0", "(= ok (|| (! x) (&& a (!= b 0))))");
    expect_expression("!!a * b", "(* (! (! a)) b)");
    expect_expression("a || b || c", "(|| (|| a b) c)");
    expect_expression("(a || b) && !test()", "(&& (|| a b) (! (call test)))");
    expect_error("!", "expected expression after '!'", 1, 2, "missing negated expression");
    expect_error("x &&", "expected expression after '&&'", 1, 5, "missing logical operand");
}

void test_calls() {
    expect_expression("read()", "(call read)");
    expect_expression("n * factorial(n - 1)", "(* n (call factorial (- n 1)))");
    expect_expression("-f(g(), x = 2, a + b * c)", "(- (call f (call g) (= x 2) (+ a (* b c))))");
    expect_error("f(,x)", "expected expression", 1, 3, "missing first argument");
    expect_error("f(1,)", "expected expression", 1, 5, "trailing argument comma");
    expect_error("f(1 2)", "expected ')'", 1, 5, "arguments need commas");
    expect_error("f(1", "expected ')'", 1, 4, "unclosed call");
    expect_error("f() = 1", "assignment target", 1, 5, "cannot assign to a call");
}

void test_trailing_tokens_and_invalid_assignments() {
    expect_error("1 2", "unexpected token '2' after expression", 1, 3,
                 "trailing tokens are rejected");
    expect_error("1 = 2", "assignment target", 1, 3, "cannot assign to a literal");
    expect_error("(a + b = 2)", "assignment target", 1, 8, "cannot assign to a sum");
    expect_error("-x = 3", "assignment target", 1, 4, "cannot assign to a negation");
    expect_error("x =", "expected expression after '='", 1, 4, "assignment requires a value");
}

void test_deep_nesting() {
    constexpr int depth = 64;
    std::string source;
    source.append(depth, '(');
    source += '1';
    source.append(depth, ')');

    const auto parsed = parse(source);
    expect_literal(root(*parsed, "deeply nested parentheses parse"), "1",
                   "reasonable nesting depth preserves the enclosed expression");
}

void test_expression_limits() {
    std::string calls;
    std::string assignments;
    for (int i = 0; i < 257; ++i) {
        calls += "f(";
        assignments += "x=";
    }
    expect_error(calls + "1" + std::string(257, ')'), "expression nesting", 1, 515,
                 "nested calls share the expression nesting limit");
    expect_error(assignments + "1", "expression nesting", 1, 515,
                 "nested assignments stop before exhausting the call stack");
    expect_error(std::string(257, '!') + "1", "expression nesting", 1, 258,
                 "unary operators count toward the nesting limit");

    std::string chain = "1";
    for (int i = 0; i < 2049; ++i) {
        chain += "+1";
    }
    expect_error(chain, "too many binary operators", 1, 4098,
                 "flat binary chains cannot produce unbounded tree depth");
}

void test_empty_token_stream() {
    const std::vector<kern::Token> tokens;
    kern::Parser parser(tokens);
    const auto result = parser.parse_expression();
    const auto* error = std::get_if<kern::ParseError>(&result);

    check(error != nullptr, "an empty token stream returns a parse error");
    if (error != nullptr) {
        check(error->location.line == 1 && error->location.column == 1,
              "the fallback EOF token has a valid location");
    }
}

}  // namespace

int main() {
    test_integer_literal();
    test_parentheses();
    test_unary_expressions();
    test_unary_associativity();
    test_parenthesized_unary();
    test_binary_operators();
    test_binary_precedence();
    test_left_associativity();
    test_comparison_and_equality_precedence();
    test_unary_precedence();
    test_missing_operands();
    test_parenthesis_errors();
    test_identifiers_and_assignments();
    test_logical_expressions();
    test_calls();
    test_trailing_tokens_and_invalid_assignments();
    test_deep_nesting();
    test_expression_limits();
    test_empty_token_stream();

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
