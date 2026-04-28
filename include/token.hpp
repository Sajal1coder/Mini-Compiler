#pragma once

#include <string>

namespace mc {

enum class TokenType {
  End,
  Identifier,
  Number,

  KwInt,
  KwFloat,
  KwIf,
  KwElse,
  KwWhile,
  KwFor,
  KwReturn,

  Plus,
  Minus,
  Star,
  Slash,
  Percent,
  Assign,
  Eq,
  Ne,
  Lt,
  Gt,
  Le,
  Ge,

  LParen,
  RParen,
  LBrace,
  RBrace,
  Comma,
  Semicolon
};

struct Token {
  TokenType type{};
  std::string lexeme;
  int line = 1;
  int col = 1;
};

std::string to_string(TokenType t);

} // namespace mc
