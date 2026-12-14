#pragma once

#include "kern/ast/expression.hpp"

#include <memory>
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

struct ReturnStmt final : Stmt {
    ReturnStmt(SourceLocation keyword_location, ExprPtr expression)
        : Stmt(keyword_location), value(std::move(expression)) {}

    ExprPtr value;
};

}  // namespace kern
