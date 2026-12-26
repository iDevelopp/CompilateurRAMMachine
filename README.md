# ARC: ALGO to RAM machine compiler

[![CI](https://github.com/iDevelopp/CompilateurRAMMachine/actions/workflows/ci.yml/badge.svg)](https://github.com/iDevelopp/CompilateurRAMMachine/actions/workflows/ci.yml)

A small compiler written in C with Flex and Bison. It translates programs written in **ALGO**, a French
pseudo-code language used for teaching, into the assembly language of a
[RAM machine](https://zanotti.univ-tln.fr/ALGO/I31/MachineRAM.html), a theoretical computer with one accumulator
and a row of registers. The repository also contains a simulator to run the result.

The project started in 2024 as coursework for the compilation course (I53) at the University of Toulon.

## What it compiles

| Feature | Status |
|---|---|
| 16-bit integer literals, `VRAI` / `FAUX`, `+ - * / %`, parentheses | Supported |
| Comparisons `< > <= >= = !=`; `ET`, `OU` (short-circuit), `NON` | Supported |
| Global and local variables, initial values, chained assignment `a <- b <- 3` | Supported |
| `SI … ALORS … SINON … FSI`, `TQ … FAIRE … FTQ`, nested | Supported |
| `LIRE()`, `ECRIRE(expression)`, `//` comments | Supported |
| Undeclared or duplicate variables | Reported with the line number |
| Functions (`ALGO`) | Parsed, then rejected with an explicit error |
| Arrays, pointers, `ALLOUER`, `RENVOYER` | Not supported (syntax error) |

When a program is rejected, the compiler exits with status 1 and writes no output file.

## Quick start

You need a C compiler, `make`, Flex and **Bison 3.6 or later**. Python 3 is only used by the tests.

```bash
sudo apt-get install build-essential bison flex   # Debian / Ubuntu
brew install bison flex                           # macOS, whose own Bison (2.3) is too old
```

```bash
git clone https://github.com/iDevelopp/CompilateurRAMMachine.git
cd CompilateurRAMMachine
make
./bin/arc test/programmes/factorielle.algo factorielle.ram
echo 5 | ./bin/ramsim factorielle.ram             # prints 120
```

On macOS the makefile finds Homebrew's Bison by itself. Elsewhere, use `make BISON=/path/to/bison`.

`arc [--asa] source.algo [output.ram]` writes `a.ram` by default. `--asa` also prints the abstract syntax tree.

## Example

This countdown:

```text
PROGRAMME()
VAR n
DEBUT
	n <- LIRE()
	TQ n > 0 FAIRE
	   ECRIRE(n)
	   n <- n - 1
	FTQ
FIN
```

compiles to the following code (the instruction number is written as a comment, the notes are added here):

```text
LOAD  #32     ; 0     stack pointer
STORE 2       ; 1
READ          ; 2     n <- LIRE()
STORE 65      ; 3
LOAD  65      ; 4     n > 0
SUB   #0      ; 5
JUMG  9       ; 6
LOAD  #0      ; 7
JUMP  10      ; 8
LOAD  #1      ; 9
JUMZ  17      ; 10    leave the loop when false
LOAD  65      ; 11    ECRIRE(n)
WRITE         ; 12
LOAD  65      ; 13    n <- n - 1
SUB   #1      ; 14
STORE 65      ; 15
JUMP  4       ; 16
STOP          ; 17
```

More programs are in [`test/programmes`](test/programmes): factorial, GCD, prime numbers and sign.

## How it works

```mermaid
flowchart LR
    S[source.algo] --> L[Lexer<br/>lexer.lex] --> P[Parser<br/>parser.y] --> T[Syntax tree<br/>asa.c]
    T --> V[Semantic pass<br/>semantic.c, ts.c] --> G[Code generation<br/>codegen.c] --> R[output.ram] --> M[Simulator<br/>ramsim.c]
```

- **Parser**: builds the tree. Precedence, from weakest to strongest, is `OU`, `ET`, `NON`, comparisons, `+ -`,
  `* / %`. The grammar has no conflicts, and the build fails if Bison reports one.
- **Semantic pass**: fills the symbol table, resolves each name in the local scope and then the global one, and
  assigns one register per variable.
- **Code generation**: every expression leaves its value in the accumulator. When the right operand is not a simple
  value, the left one is saved on a stack. Instructions are kept in memory, so forward jump targets are filled in
  once they are known.

Registers used by the generated code:

| Registers | Use |
|---|---|
| 0 | Accumulator |
| 1 | Temporary value |
| 2 | Stack pointer |
| 33 to 64 | Stack for intermediate results (32 slots, depth checked at compile time) |
| 65 and up | Variables |

```text
src/, include/     compiler sources
tools/ramsim.c     RAM machine simulator
test/              unit and end-to-end tests; exemple*.algo come from the assignment
lib/RAM_OS.ram     runtime planned for function calls, not used yet
doc/               language description and 2024 project report (French)
```

## Tests and quality

| Command | Purpose |
|---|---|
| `make test` | Unit tests, then compiles and runs ALGO programs |
| `make sanitize` | Same tests with AddressSanitizer and UndefinedBehaviorSanitizer |
| `make coverage` | Coverage report (needs `gcovr`), fails under 90 % of lines |
| `make lint` | `clang-tidy` |

The end-to-end tests include 500 random expressions compared with an independent evaluation in Python. Measured
coverage: 97.7 % of lines and 84.9 % of branches (GCC). Most of the uncovered lines handle memory allocation failures.

[GitHub Actions](.github/workflows/ci.yml) runs the build, the tests and the sanitizers with GCC and Clang on Linux
and Clang on macOS, then the static analysis and the coverage check.

## Known limitations

- Functions and arrays are the main missing features, so two of the assignment's five examples (`exemple3`,
  `exemple4`) cannot be compiled. `exemple2` and `exemple2bis` are rejected on purpose: they use undeclared variables.
- There is no type checking: booleans are the integers 0 and 1, and any non-zero value is true.
- Uninitialised variables are not reported. They are 0 in the bundled simulator.
- Literals are limited to 32767, but arithmetic is not reduced to 16 bits at run time.
- The bundled simulator has 1024 registers, so a program with more than 959 variables compiles but does not run.
- Syntax error messages come from Bison and are in English; the others are in French.

## Possible improvements

1. Function calls with `RENVOYER`, using the stack routine sketched in `lib/RAM_OS.ram`.
2. Arrays, then pointers and `ALLOUER`.
3. Shorter code for conditions, by jumping directly on the comparison instead of computing 0 or 1 first.

## Credits

Nicolas Méloni (University of Toulon) wrote the assignment and provided the project skeleton, including the symbol
table module (`ts.c`, `ts.h`): see the [course page](https://meloni.univ-tln.fr/enseignement/compil/compilation.html).
The RAM machine model follows Jean-Pierre Zanotti's course.

No licence has been chosen for this repository yet.
