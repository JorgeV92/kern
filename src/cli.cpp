#include "kern/cli.hpp"

#include "kern/source.hpp"

#include <ostream>
#include <string>

namespace kern {

int run_cli(const std::vector<std::string_view>& arguments,
            std::ostream& output,
            std::ostream& error) {
    if (arguments.empty()) {
        error << "kern: missing source file\n"
              << "usage: kern <source-file>\n";
        return 2;
    }

    if (arguments.size() != 1) {
        error << "kern: expected exactly one source file\n"
              << "usage: kern <source-file>\n";
        return 2;
    }

    const std::string path(arguments.front());
    const SourceResult source = read_source_file(path);
    if (const auto* file_error = std::get_if<FileError>(&source)) {
        error << "kern: " << file_error->message << " '" << path << "'\n";
        return 1;
    }

    output << "kern: interpretation is not implemented yet\n";
    return 0;
}

}  // namespace kern
