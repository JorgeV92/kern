# Kern language support

Kern can tokenize its current C subset, but does not parse or interpret source
yet.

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

## Command-line behavior

```sh
kern <source-file>
kern --tokens <source-file>
```

The first form reads the file and reports that interpretation is unavailable.
The second prints the token kind, original lexeme, and starting location of
each token, including end of file.

- Exit status `0`: the requested file read or tokenization succeeded.
- Exit status `1`: the file could not be read or contains a lexical error in
  token mode.
- Exit status `2`: the command-line arguments were invalid.

No C code is executed. Successful tokenization does not imply that the source
is syntactically or semantically valid C.
