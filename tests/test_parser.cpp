#include "lexer.hpp"
#include "parser.hpp"

#include <cassert>

int main() {
  mc::Lexer lx("int main(){ int a=2+3; return a; }");
  auto tokens = lx.tokenize();
  mc::Parser p(tokens);
  auto prog = p.parse_program();
  assert(prog.functions.size() == 1);
  assert(prog.functions[0]->name == "main");
  assert(!prog.functions[0]->body->statements.empty());
  return 0;
}
