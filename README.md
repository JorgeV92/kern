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

The following demonstrates the kind of C program Kern aims to support:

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

- [ ] Tokenization and lexical analysis
- [ ] Recursive descent parser
- [ ] Abstract Syntax Tree
- [ ] Arithmetic and logical expressions

### Phase 2 — Language Features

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

Run the command-line program with a source file, inspect its tokens, or print an
expression AST:

```sh
./build/kern path/to/program.c
./build/kern --tokens examples/hello.c
./build/kern --ast examples/expression.c
```

Kern currently tokenizes source files and parses expressions, but does not parse
statements or interpret programs. See [language support](docs/language.md) for
current behavior and limitations.

## References

- Brian W. Kernighan and Dennis M. Ritchie — *The C Programming Language*
- Robert Nystrom — [Crafting Interpreters](https://craftinginterpreters.com/)
- Nora Sandler — *Writing a C Compiler*
- [LLVM Project](https://llvm.org/)

## Status

Kern is in early development. The initial focus is on building a minimal interpreter and incrementally expanding its support for the C programming language.

## License

License to be determined.
