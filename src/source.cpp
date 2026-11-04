#include "kern/source.hpp"

#include <fstream>
#include <sstream>

namespace kern {

SourceResult read_source_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return FileError{"could not open source file"};
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        return FileError{"error while reading source file"};
    }

    return buffer.str();
}

}  // namespace kern
