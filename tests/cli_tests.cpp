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

void test_token_mode(const std::filesystem::path& directory) {
    const auto source_path = directory / "tokens.c";
    write_file(source_path, "int main() {\n    return 2 + 3 * 4;\n}\n");
    const std::string filename = source_path.string();

    const auto result = invoke_cli({"--tokens", filename});
    check(result.status == 0, "token mode succeeds for a valid lexical subset");
    check(result.error.empty(), "successful tokenization produces no error output");
    check(result.output.find("1:1 KwInt") != std::string::npos,
          "token output includes keyword names and locations");
    check(result.output.find("1:5 Identifier") != std::string::npos,
          "token output includes identifiers");
    check(result.output.find("\"main\"") != std::string::npos,
          "token output includes original lexemes");
    check(result.output.find("IntegerLiteral") != std::string::npos,
          "token output includes integer literals");
    check(result.output.find("4:1 EndOfFile") != std::string::npos,
          "token output includes the final EOF token");
    check(result.output.find("interpretation is not implemented") == std::string::npos,
          "token mode does not print the ordinary CLI message");

    const auto missing_path = invoke_cli({"--tokens"});
    check(missing_path.status == 2, "token mode requires a source path");
    check(missing_path.error.find("--tokens requires a source file") != std::string::npos,
          "missing token-mode paths produce a useful diagnostic");
}

void test_token_mode_error(const std::filesystem::path& directory) {
    const auto source_path = directory / "invalid.c";
    write_file(source_path, "int @");
    const std::string filename = source_path.string();

    const auto result = invoke_cli({"--tokens", filename});
    check(result.status == 1, "lexical errors return a nonzero status");
    check(result.output.empty(), "lexical errors do not print a partial token stream");
    check(result.error.find(filename + ":1:5: error:") != std::string::npos,
          "lexical diagnostics include the path and source location");
    check(result.error.find("unsupported character '@'") != std::string::npos,
          "lexical diagnostics explain the invalid character");
}

void test_ast_mode(const std::filesystem::path& directory) {
    const auto source_path = directory / "expression.c";
    write_file(source_path, "1 + 2 * 3\n");
    const std::string filename = source_path.string();

    const auto result = invoke_cli({"--ast", filename});
    check(result.status == 0, "AST mode succeeds for a valid expression");
    check(result.output == "(+ 1 (* 2 3))\n", "AST mode prints deterministic prefix notation");
    check(result.error.empty(), "successful AST printing produces no error output");

    const auto missing_path = invoke_cli({"--ast"});
    check(missing_path.status == 2, "AST mode requires a source path");
    check(missing_path.error.find("--ast requires a source file") != std::string::npos,
          "missing AST-mode paths produce a useful diagnostic");
}

void test_program_ast(const std::filesystem::path& directory) {
    const auto path = directory / "factorial.c";
    const std::string filename = path.string();
    write_file(path, R"(// Recursive factorial
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}
int main() {
    int result = factorial(5);
    return result;
}
)");
    const auto result = invoke_cli({"--ast", filename});
    check(result.status == 0 && result.error.empty(), "AST mode accepts a complete program");
    check(result.output ==
              "(program (function int factorial (params (int n)) (block"
              " (if (<= n 1) (block (return 1))) (return (* n (call factorial (- n 1))))))"
              " (function int main (params) (block (decl int result (call factorial 5))"
              " (return result))))\n",
          "program AST preserves function order, control flow and recursive calls");

    write_file(path, "int first() { return 1; }\r\nint second() {\r\n    return 2\r\n}");
    const auto invalid = invoke_cli({"--ast", filename});
    check(invalid.status == 1 && invalid.output.empty(),
          "a malformed second function does not print a partial AST");
    check(invalid.error == filename + ":4:1: error: expected ';' after return value\n",
          "program syntax errors include the path, line and column");
}

void test_ast_mode_errors(const std::filesystem::path& directory) {
    const auto parse_path = directory / "parse-error.c";
    write_file(parse_path, "1 +");
    const std::string parse_filename = parse_path.string();

    const auto parse_result = invoke_cli({"--ast", parse_filename});
    check(parse_result.status == 1, "syntax errors return a nonzero AST-mode status");
    check(parse_result.output.empty(), "syntax errors do not print a partial AST");
    check(parse_result.error.find(parse_filename + ":1:4: error:") != std::string::npos,
          "parser diagnostics include the path and source location");
    check(parse_result.error.find("expected expression after '+'") != std::string::npos,
          "parser diagnostics explain the missing operand");

    const auto lexical_path = directory / "ast-lexical-error.c";
    write_file(lexical_path, "1 + @");
    const std::string lexical_filename = lexical_path.string();

    const auto lexical_result = invoke_cli({"--ast", lexical_filename});
    check(lexical_result.status == 1, "lexical errors return a nonzero AST-mode status");
    check(lexical_result.error.find("unsupported character '@'") != std::string::npos,
          "AST mode preserves lexer diagnostics");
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
    test_token_mode(temporary_directory.path());
    test_token_mode_error(temporary_directory.path());
    test_ast_mode(temporary_directory.path());
    test_program_ast(temporary_directory.path());
    test_ast_mode_errors(temporary_directory.path());
    test_missing_file(temporary_directory.path());

    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed\n";
        return 1;
    }

    std::cout << checks << " checks passed\n";
    return 0;
}
