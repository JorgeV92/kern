#pragma once

#include "kern/ast/expression.hpp"

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace kern {

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

struct Stmt {
    explicit Stmt(SourceLocation source_location) : location(source_location) {}
    virtual ~Stmt() = default;

    Stmt(const Stmt&) = delete;
    Stmt& operator=(const Stmt&) = delete;
    Stmt(Stmt&&) = delete;
    Stmt& operator=(Stmt&&) = delete;

    SourceLocation location;
};

struct BlockStmt final : Stmt {
    explicit BlockStmt(SourceLocation brace_location) : Stmt(brace_location) {}

    std::vector<StmtPtr> statements;
};

struct VarDeclStmt final : Stmt {
    VarDeclStmt(SourceLocation keyword_location, const Token& identifier, ExprPtr init)
        : Stmt(keyword_location), name(identifier.lexeme), name_location(identifier.location),
          initializer(std::move(init)) {}

    std::string_view name;
    SourceLocation name_location;
    ExprPtr initializer;  // Null for a declaration without an initializer.
};

struct ExprStmt final : Stmt {
    ExprStmt(SourceLocation source_location, ExprPtr expr)
        : Stmt(source_location), expression(std::move(expr)) {}

    ExprPtr expression;  // Null for an empty statement.
};

struct ReturnStmt final : Stmt {
    ReturnStmt(SourceLocation keyword_location, ExprPtr expression)
        : Stmt(keyword_location), value(std::move(expression)) {}

    ExprPtr value;
};

}  // namespace kern
