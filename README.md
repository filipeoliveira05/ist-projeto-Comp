# P6 Compiler Project

This repository contains a full compiler for the P6 language, developed in the context of the Compilers course.

P6 is an imperative language with:
- balanced ternary integers (`int`, stored in 64 bits),
- ternary real numbers (`real`, Takum3, stored in 128 bits),
- strings,
- pointers,
- functions and a `begin ... end` main program.

The compiler pipeline includes lexical analysis, parsing, AST construction, semantic analysis (type checking), XML generation, and x86/Postfix code generation.

## Project Structure

Main files and folders:
- `p6_scanner.l`: Flex scanner (lexer)
- `p6_parser.y`: Bison parser (grammar and AST construction)
- `ast/`: P6 AST node definitions
- `targets/type_checker.cpp`: semantic analysis and type checking
- `targets/xml_writer.cpp`: XML target emitter (AST dump)
- `targets/postfix_writer.cpp`: Postfix/x86 code generation
- `targets/frame_size_calculator.cpp`: local frame size pre-pass
- `factory.*`: compiler target factory
- `docs/`: project notes and language references

Generated files (not tracked) are recreated by `make`.

## Implemented Features

The compiler supports:
- lexical analysis with keywords, identifiers, literals, comments, and escapes,
- grammar for declarations, expressions, control flow, functions, and blocks,
- P6 type system (`int`, `real`, `string`, pointer, function types),
- semantic checks for expressions, assignments, calls, and return types,
- AST visitors for XML and code generation,
- stack-frame sizing for local variables and temporary scratch needs,
- code generation for:
	- arithmetic and logical expressions,
	- pointer operations and indexing,
	- function declaration/definition/call,
	- `if` / `if-else` / `while` / `stop` / `next` / `return`,
	- program entry (`_main`) and external RTS calls,
	- ternary-specific runtime operations (balanced3/takum3 helpers).

## Build Requirements

You need:
- `g++` with C++23 support,
- `flex`,
- `bison`,
- `yasm` (to assemble generated `.asm`),
- course support libraries/tools (`cdk`, `rts`) installed in a path compatible with `Makefile`.

By default, `Makefile` expects:
- `ROOT=$HOME/compiladores/root`

and uses:
- includes from `$ROOT/usr/include`
- libraries from `$ROOT/usr/lib`
- CDK helper binary from `$ROOT/usr/bin/cdk`

Adjust `ROOT` in `Makefile` if your local setup is different.

## How to Build

From the project root:

```bash
make
```

This generates the `p6` compiler executable and all required generated sources.

To clean generated artifacts:

```bash
make clean
```

## How to Run Locally

### 1. Compile a P6 source file to assembly

```bash
./p6 --target asm path/to/program.p6
```

This produces `path/to/program.asm`.

### 2. Assemble

```bash
yasm -felf32 path/to/program.asm
```

This produces `path/to/program.o`.

### 3. Link with RTS

```bash
ld -melf_i386 -o program path/to/program.o -lrts
```

Depending on your setup, you may need to add the RTS library path, for example:

```bash
ld -melf_i386 -L$HOME/compiladores/root/usr/lib -o program path/to/program.o -lrts
```

### 4. Execute

```bash
./program
```

## Typical Workflow

```bash
make
./p6 --target asm tests/sample.p6
yasm -felf32 tests/sample.asm
ld -melf_i386 -L$HOME/compiladores/root/usr/lib -o sample tests/sample.o -lrts
./sample
```

## Notes

- If `make` fails due to missing tools/libraries, verify your local CDK/RTS installation and `ROOT` path.
