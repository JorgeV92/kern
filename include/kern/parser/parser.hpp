#pragma once

#include "kern/ast/expression.hpp"
#include "kern/ast/program.hpp"
#include "kern/lexer/token.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace kern {

struct ParseError {
    SourceLocation location;
    std::string message;
};

using ParseResult = std::variant<ExprPtr, ParseError>;
using ProgramResult = std::variant<Program, ParseError>;

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);

    [[nodiscard]] ParseResult parse_expression();
    [[nodiscard]] ProgramResult parse_program();

private:
    static constexpr std::size_t max_nesting = 256;
    static constexpr std::size_t max_binary_operators = 2048;

    using FunctionResult = std::variant<Function, ParseError>;
    using BlockResult = std::variant<std::unique_ptr<BlockStmt>, ParseError>;
    using StatementResult = std::variant<StmtPtr, ParseError>;

    FunctionResult parse_function();
    BlockResult parse_block(std::size_t depth);
    StatementResult parse_declaration();
    StatementResult parse_statement(std::size_t depth);
    StatementResult parse_control_statement(std::size_t depth);

    ParseResult parse_assignment(std::size_t depth = 0);
    ParseResult parse_binary(int min_precedence, std::size_t depth);
    ParseResult parse_unary(std::size_t depth);
    ParseResult parse_primary(std::size_t depth);
    ParseResult parse_call(const Token& callee, std::size_t depth);

    [[nodiscard]] const Token& peek() const;
    [[nodiscard]] const Token& previous() const;
    const Token& advance();
    [[nodiscard]] bool at_end() const;
    [[nodiscard]] bool check(TokenKind kind) const;
    bool match(TokenKind kind);

    const std::vector<Token>& tokens_;
    std::size_t current_ = 0;
    std::size_t binary_count_ = 0;
    Token eof_token_{TokenKind::EndOfFile, {}, {}};
};

}  // namespace kern
