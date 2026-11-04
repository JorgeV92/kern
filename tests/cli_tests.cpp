#include "kern/cli.hpp"
#include "kern/source.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, std::string_view description) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        const auto unique = std::chrono::high_resolution_clock::now()
                                .time_since_epoch()
                                .count();
        path_ = std::filesystem::temp_directory_path()
                / ("kern-tests-" + std::to_string(unique));
        if (!std::filesystem::create_directory(path_)) {
            throw std::runtime_error("could not create temporary test directory");
        }
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
    TemporaryDirectory(TemporaryDirectory&&) = delete;
    TemporaryDirectory& operator=(TemporaryDirectory&&) = delete;

    ~TemporaryDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    [[nodiscard]] const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

void write_file(const std::filesystem::path& path, std::string_view contents) {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("could not create temporary test file");
    }

    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (!output) {
        throw std::runtime_error("could not write temporary test file");
    }
}

struct CliResult {
    int status;
    std::string output;
    std::string error;
};

CliResult invoke_cli(const std::vector<std::string_view>& arguments) {
    std::ostringstream output;
    std::ostringstream error;
    const int status = kern::run_cli(arguments, output, error);
    return {status, output.str(), error.str()};
}

void test_source_reading(const std::filesystem::path& directory) {
    const auto source_path = directory / "valid.c";
    const std::string contents = "int main() { return 0; }\n";
    write_file(source_path, contents);

    const auto result = kern::read_source_file(source_path);
    check(std::holds_alternative<std::string>(result),
          "a readable file returns source contents");
    if (const auto* actual = std::get_if<std::string>(&result)) {
        check(*actual == contents, "source contents are preserved exactly");
    }

    const auto missing = kern::read_source_file(directory / "missing.c");
    check(std::holds_alternative<kern::FileError>(missing),
          "a missing file returns a file error");
}

void test_valid_file(const std::filesystem::path& directory) {
    const auto source_path = directory / "program.c";
    write_file(source_path, "int main() { return 14; }\n");
    const std::string filename = source_path.string();

    const auto result = invoke_cli({filename});
    check(result.status == 0, "a readable source file exits successfully");
    check(result.output == "kern: interpretation is not implemented yet\n",
          "a readable source file reports that interpretation is unavailable");
    check(result.error.empty(), "a readable source file produces no error output");
}

void test_empty_file(const std::filesystem::path& directory) {
    const auto source_path = directory / "empty.c";
    write_file(source_path, "");
    const std::string filename = source_path.string();

    const auto result = invoke_cli({filename});
    check(result.status == 0, "an empty but readable file is accepted");
}

void test_invalid_arguments() {
    const auto no_arguments = invoke_cli({});
    check(no_arguments.status == 2, "missing arguments return the usage status");
    check(no_arguments.error.find("missing source file") != std::string::npos,
          "missing arguments explain the problem");
    check(no_arguments.error.find("usage: kern <source-file>") != std::string::npos,
          "missing arguments display usage");

    const auto too_many = invoke_cli({"first.c", "second.c"});
    check(too_many.status == 2, "extra arguments return the usage status");
    check(too_many.error.find("expected exactly one source file") != std::string::npos,
          "extra arguments explain the problem");
}

void test_missing_file(const std::filesystem::path& directory) {
    const std::string filename = (directory / "does-not-exist.c").string();
    const auto result = invoke_cli({filename});

    check(result.status == 1, "an unreadable source file returns the I/O status");
    check(result.output.empty(), "an unreadable source file produces no standard output");
    check(result.error.find("could not open source file") != std::string::npos,
          "an unreadable source file reports the I/O error");
    check(result.error.find(filename) != std::string::npos,
          "the I/O diagnostic includes the source path");
}

}  // namespace

int main() {
    const TemporaryDirectory temporary_directory;

    test_source_reading(temporary_directory.path());
    test_valid_file(temporary_directory.path());
    test_empty_file(temporary_directory.path());
    test_invalid_arguments();
    test_missing_file(temporary_directory.path());

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
