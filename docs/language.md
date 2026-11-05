# Kern language support

Kern can tokenize its current C subset and parse expression-only source into an
AST. It does not parse statements or execute programs yet.

## Lexical syntax

The lexer recognizes decimal integer literals, identifiers, the keywords `int`,
`return`, `if`, `else`, and `while`, arithmetic and comparison operators,
assignment, parentheses, braces, semicolons, and commas. It skips whitespace,
`//` line comments, and non-nested `/* ... */` block comments.

Identifiers contain ASCII letters, digits, and underscores, and cannot start
with a digit. Integer literals are sequences of decimal digits stored as their
original text. Numeric conversion, overflow checks, hexadecimal and octal
forms, suffixes, and floating-point literals are not implemented. Unsupported
characters, a standalone `!`, and unterminated block comments are lexical
errors.

Source offsets are zero-based byte offsets. Lines and columns are one-based,
and columns count bytes rather than terminal display width. LF (`\n`), CRLF
(`\r\n`), and standalone CR (`\r`) each count as one line ending.

## Expression syntax

```ebnf
expression     = equality ;
equality       = comparison ( ( "==" | "!=" ) comparison )* ;
comparison     = term ( ( "<" | "<=" | ">" | ">=" ) term )* ;
term           = factor ( ( "+" | "-" ) factor )* ;
factor         = unary ( ( "*" | "/" ) unary )* ;
unary          = ( "+" | "-" ) unary | primary ;
primary        = INTEGER | "(" expression ")" ;
```

Binary operators associate to the left, and unary operators associate to the
right. Identifiers and assignments are recognized by the lexer but rejected by
the expression parser. Integer conversion and evaluation are not implemented.
Recursive descent uses call-stack space proportional to parenthesis and unary
nesting depth.

## Command-line behavior

```sh
kern <source-file>
kern --tokens <source-file>
kern --ast <source-file>
```

The first form reads the file and reports that interpretation is unavailable.
The second prints tokens and their locations. The third parses one complete
expression and prints its AST in prefix notation without executing it.

- Exit status `0`: the requested read, tokenization, or expression parse
  succeeded.
- Exit status `1`: file I/O failed, or token/AST inspection found a lexical or
  syntax error.
- Exit status `2`: the command-line arguments were invalid.

Successful expression parsing does not imply that a complete C translation unit
is valid. Statements, functions, semantic analysis, and execution remain
unsupported.
