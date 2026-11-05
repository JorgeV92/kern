#pragma once

#include "kern/ast/expression.hpp"

#include <string>

namespace kern {

[[nodiscard]] std::string print_expression(const Expr& expression);

}  // namespace kern
