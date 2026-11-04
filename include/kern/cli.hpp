#pragma once

#include <iosfwd>
#include <string_view>
#include <vector>

namespace kern {

[[nodiscard]] int run_cli(const std::vector<std::string_view>& arguments,
                          std::ostream& output,
                          std::ostream& error);

}  // namespace kern
