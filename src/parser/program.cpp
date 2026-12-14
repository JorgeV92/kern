#include "kern/parser/parser.hpp"

#include <memory>
#include <utility>

namespace kern {

ProgramResult Parser::parse_program() {
    Program program;
    do {
        FunctionResult function = parse_function();
        if (const auto* error = std::get_if<ParseError>(&function)) {
            return *error;
        }
        program.functions.push_back(std::move(std::get<Function>(function)));
    } while (!at_end());
    return program;
}

Parser::FunctionResult Parser::parse_function() {
    if (!match(TokenKind::KwInt)) {
        return ParseError{peek().location, "expected 'int' to start a function definition"};
    }
    if (!match(TokenKind::Identifier)) {
        return ParseError{peek().location, "expected function name after 'int'"};
    }
    const Token name = previous();
    if (!match(TokenKind::LeftParen)) {
        return ParseError{peek().location, "expected '(' after function name"};
    }

    std::vector<Parameter> parameters;
    if (!check(TokenKind::RightParen)) {
        do {
            if (!match(TokenKind::KwInt)) {
                return ParseError{peek().location, "expected 'int' before parameter name"};
            }
            if (!match(TokenKind::Identifier)) {
                return ParseError{peek().location, "expected parameter name after 'int'"};
            }
            parameters.push_back({previous().location, previous().lexeme});
        } while (match(TokenKind::Comma));
    }
    if (!match(TokenKind::RightParen)) {
        return ParseError{peek().location, "expected ')' after function parameters"};
    }

    BlockResult body = parse_block(0);
    if (const auto* error = std::get_if<ParseError>(&body)) {
        return *error;
    }
    return Function{name.location, name.lexeme, std::move(parameters),
                    std::move(std::get<std::unique_ptr<BlockStmt>>(body))};
}

Parser::BlockResult Parser::parse_block(std::size_t depth) {
    if (!match(TokenKind::LeftBrace)) {
        return ParseError{peek().location, "expected '{' to start function body"};
    }
    auto block = std::make_unique<BlockStmt>(previous().location);
    while (!match(TokenKind::RightBrace)) {
        if (at_end()) {
            return ParseError{peek().location, "expected '}' to close block"};
        }
        if (check(TokenKind::KwElse)) {
            return ParseError{peek().location, "unexpected 'else' without a matching 'if'"};
        }
        StatementResult statement = check(TokenKind::KwInt) ? parse_declaration()
                                                            : parse_statement(depth);
        if (const auto* error = std::get_if<ParseError>(&statement)) {
            return *error;
        }
        block->statements.push_back(std::move(std::get<StmtPtr>(statement)));
    }
    return block;
}

Parser::StatementResult Parser::parse_declaration() {
    const SourceLocation location = advance().location;
    if (!match(TokenKind::Identifier)) {
        return ParseError{peek().location, "expected variable name after 'int'"};
    }
    const Token name = previous();
    ExprPtr initializer;
    if (match(TokenKind::Equal)) {
        ParseResult value = parse_assignment();
        if (const auto* error = std::get_if<ParseError>(&value)) {
            return *error;
        }
        initializer = std::move(std::get<ExprPtr>(value));
    }
    if (!match(TokenKind::Semicolon)) {
        return ParseError{peek().location, "expected ';' after variable declaration"};
    }
    return StmtPtr(std::make_unique<VarDeclStmt>(location, name, std::move(initializer)));
}

Parser::StatementResult Parser::parse_statement(std::size_t depth) {
    const bool control = check(TokenKind::KwIf) || check(TokenKind::KwWhile);
    if (depth >= max_nesting && (control || check(TokenKind::LeftBrace))) {
        return ParseError{peek().location, "statement nesting limit exceeded"};
    }
    if (control) {
        return parse_control_statement(depth);
    }
    if (check(TokenKind::KwElse)) {
        return ParseError{peek().location, "expected statement before 'else'"};
    }
    if (check(TokenKind::KwInt)) {
        return ParseError{peek().location, "enclose the declaration in braces to form a statement"};
    }
    if (at_end() || check(TokenKind::RightBrace)) {
        return ParseError{peek().location, "expected statement"};
    }
    if (check(TokenKind::LeftBrace)) {
        BlockResult block = parse_block(depth + 1);
        if (const auto* error = std::get_if<ParseError>(&block)) {
            return *error;
        }
        return StmtPtr(std::move(std::get<std::unique_ptr<BlockStmt>>(block)));
    }

    const SourceLocation location = peek().location;
    if (match(TokenKind::Semicolon)) {
        return StmtPtr(std::make_unique<ExprStmt>(location, nullptr));
    }
    const bool is_return = match(TokenKind::KwReturn);
    ParseResult value = parse_assignment();
    if (const auto* error = std::get_if<ParseError>(&value)) {
        return *error;
    }
    if (!match(TokenKind::Semicolon)) {
        return ParseError{peek().location, is_return ? "expected ';' after return value"
                                                     : "expected ';' after expression"};
    }
    if (is_return) {
        return StmtPtr(std::make_unique<ReturnStmt>(location, std::move(std::get<ExprPtr>(value))));
    }
    return StmtPtr(std::make_unique<ExprStmt>(location, std::move(std::get<ExprPtr>(value))));
}

Parser::StatementResult Parser::parse_control_statement(std::size_t depth) {
    const Token keyword = advance();
    const bool is_while = keyword.kind == TokenKind::KwWhile;
    if (!match(TokenKind::LeftParen)) {
        return ParseError{peek().location, is_while ? "expected '(' after 'while'"
                                                    : "expected '(' after 'if'"};
    }
    ParseResult test = parse_assignment();
    if (const auto* error = std::get_if<ParseError>(&test)) {
        return *error;
    }
    if (!match(TokenKind::RightParen)) {
        return ParseError{peek().location, "expected ')' after condition"};
    }

    StatementResult body = parse_statement(depth + 1);
    if (const auto* error = std::get_if<ParseError>(&body)) {
        return *error;
    }
    auto condition = std::move(std::get<ExprPtr>(test));
    auto statement = std::move(std::get<StmtPtr>(body));
    if (is_while) {
        return StmtPtr(std::make_unique<WhileStmt>(keyword.location, std::move(condition),
                                                  std::move(statement)));
    }

    // Parsing the then branch first binds each else to the nearest unmatched if.
    StmtPtr alternative;
    if (match(TokenKind::KwElse)) {
        StatementResult branch = parse_statement(depth + 1);
        if (const auto* error = std::get_if<ParseError>(&branch)) {
            return *error;
        }
        alternative = std::move(std::get<StmtPtr>(branch));
    }
    return StmtPtr(std::make_unique<IfStmt>(keyword.location, std::move(condition),
                                            std::move(statement), std::move(alternative)));
}

}  // namespace kern
