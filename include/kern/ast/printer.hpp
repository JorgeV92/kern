#pragma once

#include "kern/ast/expression.hpp"
#include "kern/ast/program.hpp"

#include <string>

namespace kern {

[[nodiscard]] std::string print_expression(const Expr& expression);
[[nodiscard]] std::string print_program(const Program& program);

}  // namespace kern
