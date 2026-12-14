#include "kern/cli.hpp"

#include "kern/ast/printer.hpp"
#include "kern/lexer/lexer.hpp"
#include "kern/parser/parser.hpp"
#include "kern/source.hpp"

#include <iomanip>
#include <ostream>
#include <string>
#include <vector>

namespace kern {
namespace {

void print_usage(std::ostream& error) {
    error << "usage: kern <source-file>\n"
          << "       kern --tokens <source-file>\n"
          << "       kern --ast <source-file>\n";
}

void print_tokens(const std::vector<Token>& tokens, std::ostream& output) {
    for (const Token& token : tokens) {
        output << token.location.line << ':' << token.location.column << ' ';
        if (token.kind == TokenKind::EndOfFile) {
            output << "EndOfFile\n";
            continue;
        }

        output << std::left << std::setw(16) << token_kind_name(token.kind) << '"'
               << token.lexeme << "\"\n";
    }
}

}  // namespace

int run_cli(const std::vector<std::string_view>& arguments,
            std::ostream& output,
            std::ostream& error) {
    if (arguments.empty()) {
        error << "kern: missing source file\n";
        print_usage(error);
        return 2;
    }

    if (arguments.size() == 1
        && (arguments.front() == "--tokens" || arguments.front() == "--ast")) {
        error << "kern: " << arguments.front() << " requires a source file\n";
        print_usage(error);
        return 2;
    }

    const bool token_mode = arguments.size() == 2 && arguments.front() == "--tokens";
    const bool ast_mode = arguments.size() == 2 && arguments.front() == "--ast";
    if (arguments.size() != 1 && !token_mode && !ast_mode) {
        error << "kern: expected exactly one source file\n";
        print_usage(error);
        return 2;
    }

    const std::string path(arguments.back());
    const SourceResult source = read_source_file(path);
    if (const auto* file_error = std::get_if<FileError>(&source)) {
        error << "kern: " << file_error->message << " '" << path << "'\n";
        return 1;
    }

    if (token_mode || ast_mode) {
        const auto report_error = [&](const auto& diagnostic) {
            error << path << ':' << diagnostic.location.line << ':'
                  << diagnostic.location.column << ": error: " << diagnostic.message << '\n';
            return 1;
        };

        const auto& source_text = std::get<std::string>(source);
        Lexer lexer(source_text);
        const LexResult lex_result = lexer.tokenize();
        if (const auto* lexical_error = std::get_if<LexicalError>(&lex_result)) {
            return report_error(*lexical_error);
        }

        const auto& tokens = std::get<std::vector<Token>>(lex_result);
        if (token_mode) {
            print_tokens(tokens, output);
            return 0;
        }

        Parser parser(tokens);
        if (!tokens.empty() && tokens.front().kind == TokenKind::KwInt) {
            const ProgramResult program = parser.parse_program();
            if (const auto* parse_error = std::get_if<ParseError>(&program)) {
                return report_error(*parse_error);
            }
            output << print_program(std::get<Program>(program)) << '\n';
            return 0;
        }

        const ParseResult parse_result = parser.parse_expression();
        if (const auto* parse_error = std::get_if<ParseError>(&parse_result)) {
            return report_error(*parse_error);
        }

        output << print_expression(*std::get<ExprPtr>(parse_result)) << '\n';
        return 0;
    }

    output << "kern: interpretation is not implemented yet\n";
    return 0;
}

}  // namespace kern
