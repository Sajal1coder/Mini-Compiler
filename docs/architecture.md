# Mini Compiler Architecture

Source (.mc)
-> Lexer
-> Recursive-Descent Parser
-> AST
-> Semantic Analyzer
-> TAC-like IR (SSA-inspired temporary values)
-> Optimizer Pipeline
-> Linear Scan Register Allocator
-> PTX-style pseudo assembly

The control-flow model uses labels + branch/jump IR instructions and can represent if/else and loops.
