#pragma once

#include "kern/ast/statement.hpp"

#include <memory>
#include <string_view>
#include <vector>

namespace kern {

// All functions and parameters in the current subset have type int.
struct Parameter {
    SourceLocation location;
    std::string_view name;
};

struct Function {
    SourceLocation location;
    std::string_view name;
    std::vector<Parameter> parameters;
    std::unique_ptr<BlockStmt> body;
};

struct Program {
    std::vector<Function> functions;
};

}  // namespace kern
