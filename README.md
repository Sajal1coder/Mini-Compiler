# Mini Compiler (C++17)

A production-style mini compiler project that compiles a small C-like language (`.mc`) into an SSA-inspired three-address IR and emits PTX-style pseudo assembly.

## Features

- Handwritten lexer/tokenizer
- Recursive descent parser
- AST representation
- Semantic analysis (symbol table, duplicate/undeclared checks, type checks, call arity checks)
- IR generation (three-address code with labels and branches)
- Optimization passes:
  - Constant Folding
  - Constant Propagation
  - Dead Code Elimination
  - Strength Reduction
  - Common Subexpression Elimination (bonus)
- Linear scan register allocation (`r1`-`r16`, with simple spill naming)
- PTX-style pseudo assembly backend
- Unit tests for lexer/parser/optimizer

## Architecture Diagram

```text
Source Code (.mc)
  -> Lexer
  -> Parser
  -> AST
  -> Semantic Analysis
  -> IR Generation
  -> Optimization Pipeline
  -> Register Allocation
  -> PTX-style Codegen
```

## Parsing Strategy

A recursive descent parser is used with precedence levels:
1. assignment
2. equality
3. comparison
4. additive
5. multiplicative
6. unary
7. primary

Statements supported: variable declarations, assignment, expression statements, `if/else`, `while`, `for`, `return`, and block statements.

## IR Design Decisions

The IR is SSA-inspired with explicit temporaries (`t1`, `t2`, ...), explicit loads/stores for source variables, and control-flow instructions:
- `LABEL`
- `BRANCH` (conditional split)
- `JMP` (unconditional jump)
- `RET`

Arithmetic/comparison operations are three-address style.

## Register Allocation

Linear scan allocation assigns virtual values to a fixed register pool (`r1`..`r16`) using last-use information.
If registers are exhausted, values are marked as `spill_<temp>` for future stack lowering extensions.

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## CLI

```bash
./build/compiler examples/test.mc [flags]
```

Flags:
- `--emit-tokens`
- `--emit-ast`
- `--emit-ir`
- `--emit-asm`
- `--O0`, `--O1`, `--O2`

## Example

Input (`examples/test.mc`):

```c
int main(){
  int a = 2+3;
  return a;
}
```

IR (sample):

```text
t1 = const 5
store a, t1
t2 = load a
ret t2
```

PTX-style output (sample):

```asm
mov.s32 r1, 5;
mov.s32 retval, r1;
ret;
```

## Future Improvements

- Full float support in lexer/parser/IR/codegen
- SSA construction with phi nodes
- Better CFG analyses and loop-invariant code motion
- Spill lowering to stack/local memory in backend
- Function call ABI modeling and argument registers
- More robust diagnostics with source ranges
