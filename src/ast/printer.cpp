#include "kern/ast/printer.hpp"

#include <stdexcept>
#include <string>
#include <string_view>

namespace kern {
namespace {

[[nodiscard]] std::string_view symbol(UnaryOperator op) {
    switch (op) {
        case UnaryOperator::Plus:
            return "+";
        case UnaryOperator::Negate:
            return "-";
        case UnaryOperator::LogicalNot:
            return "!";
    }
    return "unknown";
}

[[nodiscard]] std::string_view symbol(BinaryOperator op) {
    switch (op) {
        case BinaryOperator::Add:
            return "+";
        case BinaryOperator::Subtract:
            return "-";
        case BinaryOperator::Multiply:
            return "*";
        case BinaryOperator::Divide:
            return "/";
        case BinaryOperator::Equal:
            return "==";
        case BinaryOperator::NotEqual:
            return "!=";
        case BinaryOperator::Less:
            return "<";
        case BinaryOperator::LessEqual:
            return "<=";
        case BinaryOperator::Greater:
            return ">";
        case BinaryOperator::GreaterEqual:
            return ">=";
        case BinaryOperator::LogicalAnd:
            return "&&";
        case BinaryOperator::LogicalOr:
            return "||";
    }
    return "unknown";
}

void append_expression(const Expr& expression, std::string& output) {
    if (const auto* literal = dynamic_cast<const IntegerLiteralExpr*>(&expression)) {
        output += literal->lexeme;
        return;
    }

    if (const auto* identifier = dynamic_cast<const IdentifierExpr*>(&expression)) {
        output += identifier->name;
        return;
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(&expression)) {
        output += "(call ";
        output += call->callee;
        for (const auto& argument : call->arguments) {
            output += ' ';
            append_expression(*argument, output);
        }
        output += ')';
        return;
    }

    if (const auto* assignment = dynamic_cast<const AssignmentExpr*>(&expression)) {
        output += "(= ";
        output += assignment->name;
        output += ' ';
        append_expression(*assignment->value, output);
        output += ')';
        return;
    }

    if (const auto* unary = dynamic_cast<const UnaryExpr*>(&expression)) {
        output += '(';
        output += symbol(unary->op);
        output += ' ';
        append_expression(*unary->operand, output);
        output += ')';
        return;
    }

    if (const auto* binary = dynamic_cast<const BinaryExpr*>(&expression)) {
        output += '(';
        output += symbol(binary->op);
        output += ' ';
        append_expression(*binary->left, output);
        output += ' ';
        append_expression(*binary->right, output);
        output += ')';
        return;
    }

    throw std::invalid_argument("unsupported expression node");
}

void append_statement(const Stmt& statement, std::string& output) {
    if (const auto* block = dynamic_cast<const BlockStmt*>(&statement)) {
        output += "(block";
        for (const auto& child : block->statements) {
            output += ' ';
            append_statement(*child, output);
        }
        output += ')';
        return;
    }

    if (const auto* variable = dynamic_cast<const VarDeclStmt*>(&statement)) {
        output += "(decl int ";
        output += variable->name;
        if (variable->initializer) {
            output += ' ';
            append_expression(*variable->initializer, output);
        }
        output += ')';
        return;
    }

    if (const auto* expr = dynamic_cast<const ExprStmt*>(&statement)) {
        if (!expr->expression) {
            output += "(empty)";
            return;
        }
        output += "(expr ";
        append_expression(*expr->expression, output);
        output += ')';
        return;
    }

    if (const auto* result = dynamic_cast<const ReturnStmt*>(&statement)) {
        output += "(return ";
        append_expression(*result->value, output);
        output += ')';
        return;
    }

    if (const auto* branch = dynamic_cast<const IfStmt*>(&statement)) {
        output += "(if ";
        append_expression(*branch->condition, output);
        output += ' ';
        append_statement(*branch->then_branch, output);
        if (branch->else_branch) {
            output += ' ';
            append_statement(*branch->else_branch, output);
        }
        output += ')';
        return;
    }

    if (const auto* loop = dynamic_cast<const WhileStmt*>(&statement)) {
        output += "(while ";
        append_expression(*loop->condition, output);
        output += ' ';
        append_statement(*loop->body, output);
        output += ')';
        return;
    }

    throw std::invalid_argument("unsupported statement node");
}

}  // namespace

std::string print_expression(const Expr& expression) {
    std::string output;
    append_expression(expression, output);
    return output;
}

std::string print_program(const Program& program) {
    std::string output = "(program";
    for (const auto& function : program.functions) {
        output += " (function int ";
        output += function.name;
        output += " (params";
        for (const auto& parameter : function.parameters) {
            output += " (int ";
            output += parameter.name;
            output += ')';
        }
        output += ") ";
        append_statement(*function.body, output);
        output += ')';
    }
    output += ')';
    return output;
}

}  // namespace kern
