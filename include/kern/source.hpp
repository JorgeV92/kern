#pragma once

#include <filesystem>
#include <string>
#include <variant>

namespace kern {

struct FileError {
    std::string message;
};

using SourceResult = std::variant<std::string, FileError>;

[[nodiscard]] SourceResult read_source_file(const std::filesystem::path& path);

}  // namespace kern
