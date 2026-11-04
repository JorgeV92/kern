# Kern language support

Kern does not interpret C source yet. The command-line program currently checks
that it received exactly one argument and that the named file can be read.

## Supported syntax

None. Lexing, parsing, semantic analysis, and evaluation will be added in later
milestones.

## Command-line behavior

```sh
kern <source-file>
```

- Exit status `0`: the file was read; interpretation is not implemented.
- Exit status `1`: the source file could not be opened or read.
- Exit status `2`: the command-line arguments were invalid.

No C code is executed, and a successful file read does not imply that the source
is valid C.
