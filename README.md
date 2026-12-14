<img src="images/k.png" alt="Kern" width="627">

# Kern

*A small C interpreter, built from scratch.*

Kern is a lightweight interpreter for a subset of the C programming language. The project explores the foundations of programming language implementation, including lexical analysis, parsing, abstract syntax trees, semantic analysis, and execution.

The goal is to understand how C programs work internally by building an interpreter from first principles.

## Goals

- Implement a lexer and parser for a subset of C.
- Construct an Abstract Syntax Tree (AST).
- Support variables, expressions, and control flow.
- Implement functions and local scopes.
- Explore C's type system and memory model.
- Keep the codebase small, readable, and easy to extend.

## Architecture

Kern follows a traditional interpreter pipeline:

```text
Source Code (.c)
       |
       v
     Lexer
       |
       v
     Parser
       |
       v
 Abstract Syntax Tree
       |
       v
 Semantic Analysis
       |
       v
   Interpreter
       |
       v
     Output
```

### Components

| Component | Description |
|-----------|-------------|
| Lexer | Converts source code into tokens. |
| Parser | Analyzes tokens and builds an AST. |
| AST | Represents the structure of the program. |
| Semantic Analyzer | Performs type checking and scope resolution. |
| Interpreter | Evaluates expressions and executes statements. |

## Example

Kern can parse [this factorial program](examples/factorial.c) into an AST.

```c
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
```

## Roadmap

### Phase 1 — Foundations

- [x] Tokenization and lexical analysis
- [x] Recursive descent parser
- [x] Abstract Syntax Tree
- [x] Arithmetic and logical expression parsing

### Phase 2 — Language Features

The parser recognizes local `int` declarations, assignments, conditionals,
`while` loops, and function definitions and calls. The items below track
their behavior during analysis and execution.

- [ ] Variables and assignments
- [ ] Primitive types
- [ ] Conditional statements
- [ ] `while` and `for` loops
- [ ] Functions and recursion
- [ ] Local and global scopes

### Phase 3 — Advanced Features

- [ ] Pointers and memory operations
- [ ] Arrays and strings
- [ ] Structures
- [ ] Type checking and semantic analysis
- [ ] Improved diagnostics and error reporting

### Phase 4 — Future Exploration

- [ ] Bytecode-based execution
- [ ] Virtual machine implementation
- [ ] Performance optimizations
- [ ] Debugging and execution tracing

## Building

Kern requires CMake 3.20 or newer and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Use `--tokens` to inspect tokens and `--ast` to print the syntax tree of an
expression or program.

```sh
./build/kern --tokens examples/hello.c
./build/kern --ast examples/expression.c
./build/kern --ast examples/hello.c
./build/kern --ast examples/factorial.c
```

For `examples/hello.c`, the tree shows that multiplication binds more tightly
than addition inside the return statement.

```text
(program (function int main (params) (block (return (+ 2 (* 3 4))))))
```

Running `./build/kern path/to/program.c` without a flag only reads the file.
Semantic analysis and execution are still pending. See [language support](docs/language.md)
for the grammar and limitations.

## References

- Brian W. Kernighan and Dennis M. Ritchie — *The C Programming Language*
- Robert Nystrom — [Crafting Interpreters](https://craftinginterpreters.com/)
- Nora Sandler — *Writing a C Compiler*
- [LLVM Project](https://llvm.org/)

## Status

Kern is in early development. The initial focus is on building a minimal interpreter and incrementally expanding its support for the C programming language.

## License

License to be determined.
