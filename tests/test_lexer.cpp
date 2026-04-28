#include "lexer.hpp"

#include <cassert>

int main() {
  mc::Lexer lx("int main(){ int a = 5; return a; }");
  auto t = lx.tokenize();
  assert(t.size() > 8);
  assert(t[0].type == mc::TokenType::KwInt);
  assert(t[1].type == mc::TokenType::Identifier);
  assert(t[2].type == mc::TokenType::LParen);
  return 0;
}
