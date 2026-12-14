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
    using FunctionResult = std::variant<Function, ParseError>;
    using BlockResult = std::variant<std::unique_ptr<BlockStmt>, ParseError>;
    using StatementResult = std::variant<StmtPtr, ParseError>;

    FunctionResult parse_function();
    BlockResult parse_block();
    StatementResult parse_declaration();
    StatementResult parse_statement();
    StatementResult parse_control_statement();

    ParseResult parse_assignment();
    ParseResult parse_equality();
    ParseResult parse_comparison();
    ParseResult parse_term();
    ParseResult parse_factor();
    ParseResult parse_unary();
    ParseResult parse_primary();
    ParseResult parse_call(const Token& callee);

    [[nodiscard]] const Token& peek() const;
    [[nodiscard]] const Token& previous() const;
    const Token& advance();
    [[nodiscard]] bool at_end() const;
    [[nodiscard]] bool check(TokenKind kind) const;
    bool match(TokenKind kind);

    const std::vector<Token>& tokens_;
    std::size_t current_ = 0;
    Token eof_token_{TokenKind::EndOfFile, {}, {}};
};

}  // namespace kern
