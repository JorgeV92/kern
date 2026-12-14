# Kern language support

Kern parses a standalone expression or a program containing one or more
`int` function definitions. It prints syntax trees without executing the code.

## Lexical syntax

The lexer recognizes decimal integer literals, identifiers, the keywords `int`,
`return`, `if`, `else`, and `while`, arithmetic, comparison and logical operators,
assignment, parentheses, braces, semicolons, and commas. It skips whitespace,
`//` line comments, and non-nested `/* ... */` block comments.

Identifiers contain ASCII letters, digits, and underscores, and cannot start
with a digit. Integer literals are sequences of decimal digits stored as their
original text. Numeric conversion, overflow checks, hexadecimal and octal
forms, suffixes, and floating-point literals are not implemented. Unsupported
characters, single `&` or `|` operators, and unterminated block comments are lexical
errors.

Source offsets are zero-based byte offsets. Lines and columns are one-based,
and columns count bytes rather than terminal display width. LF (`\n`), CRLF
(`\r\n`), and standalone CR (`\r`) each count as one line ending.

## Program syntax

```ebnf
program        = function function* ;
function       = "int" IDENTIFIER "(" parameters? ")" block ;
parameters     = parameter ( "," parameter )* ;
parameter      = "int" IDENTIFIER ;
block          = "{" ( declaration | statement )* "}" ;
declaration    = "int" IDENTIFIER ( "=" expression )? ";" ;
statement      = block
               | "return" expression ";"
               | "if" "(" expression ")" statement ( "else" statement )?
               | "while" "(" expression ")" statement
               | expression? ";" ;
```

An `else` belongs to the nearest unmatched `if`. Declarations can appear
anywhere inside a block. Use braces to put a declaration in an `if` or
`while` body. Each declaration introduces one variable. An empty parameter
list is written `()`. Global variables, prototypes, `void`, and `for` loops
are outside this grammar.

## Expression syntax

```ebnf
expression     = logical_or ( "=" expression )? ;
logical_or     = logical_and ( "||" logical_and )* ;
logical_and    = equality ( "&&" equality )* ;
equality       = comparison ( ( "==" | "!=" ) comparison )* ;
comparison     = term ( ( "<" | "<=" | ">" | ">=" ) term )* ;
term           = factor ( ( "+" | "-" ) factor )* ;
factor         = unary ( ( "*" | "/" ) unary )* ;
unary          = ( "+" | "-" | "!" ) unary | primary ;
primary        = INTEGER | IDENTIFIER ( "(" arguments? ")" )? | "(" expression ")" ;
arguments      = expression ( "," expression )* ;
```

Assignment requires an identifier on the left, optionally surrounded by
parentheses. Assignment and unary operators associate to the right. Other
binary operators associate to the left. For example, `a = b = !x || y && z`
prints as `(= a (= b (|| (! x) (&& y z))))`. Calls take a function name and
zero or more comma-separated arguments.

Kern limits recursive statement and expression nesting to 256 levels each.
It also allows up to 2,048 binary operators per expression, including those
inside call arguments. These limits bound stack use during parsing, printing,
and tree destruction.

## Command-line behavior

```sh
kern <source-file>
kern --tokens <source-file>
kern --ast <source-file>
```

The first form reads the file and reports that interpretation is unavailable.
The second prints tokens and their locations. In `--ast` mode, a leading
`int` token selects program parsing. Otherwise Kern expects one standalone
expression without a trailing semicolon. Both modes consume the entire input
before printing a tree. A syntax error reports the file, line and column.

- Exit status `0` indicates a successful read, tokenization, or parse.
- Exit status `1` indicates a file I/O, lexical, or syntax error.
- Exit status `2` indicates invalid command-line arguments.

Parsing checks syntax only. Kern does not yet resolve names, check types or
argument counts, require a `main` function, or evaluate expressions.

When using `kern_core`, keep the token vector alive while using `Parser`.
The tokens and AST borrow names and literal text from the source buffer,
which must remain alive and unchanged for their lifetime.
