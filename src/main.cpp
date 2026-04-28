#include "ast.hpp"
#include "codegen_ptx.hpp"
#include "ir.hpp"
#include "lexer.hpp"
#include "optimizer.hpp"
#include "parser.hpp"
#include "semantic.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace mc;

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: compiler <file.mc> [--emit-tokens] [--emit-ast] [--emit-ir] [--emit-asm] [--O0|--O1|--O2]\n";
    return 1;
  }

  std::string path;
  bool emit_tokens = false, emit_ast = false, emit_ir = false, emit_asm = false;
  int opt = 1;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--emit-tokens") emit_tokens = true;
    else if (arg == "--emit-ast") emit_ast = true;
    else if (arg == "--emit-ir") emit_ir = true;
    else if (arg == "--emit-asm") emit_asm = true;
    else if (arg == "--O0") opt = 0;
    else if (arg == "--O1") opt = 1;
    else if (arg == "--O2") opt = 2;
    else if (!arg.empty() && arg[0] != '-') path = arg;
    else {
      std::cerr << "Unknown flag: " << arg << "\n";
      return 1;
    }
  }

  try {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open file: " + path);
    std::stringstream buf;
    buf << in.rdbuf();

    Lexer lexer(buf.str());
    auto tokens = lexer.tokenize();
    if (emit_tokens) {
      for (const auto& t : tokens) {
        std::cout << to_string(t.type) << "(" << t.lexeme << ")\n";
      }
    }

    Parser parser(tokens);
    Program ast = parser.parse_program();
    if (emit_ast) std::cout << dump_ast(ast) << "\n";

    SemanticAnalyzer sema;
    sema.analyze(ast);

    IRBuilder builder;
    auto ir = builder.build(ast);
    IROptimizer optimizer;
    optimizer.run(ir, opt);
    if (emit_ir) std::cout << dump_ir(ir) << "\n";

    PTXCodegen codegen;
    auto asm_out = codegen.generate(ir);
    if (emit_asm || (!emit_tokens && !emit_ast && !emit_ir)) {
      std::cout << asm_out;
    }

    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "Compile error: " << ex.what() << "\n";
    return 2;
  }
}
