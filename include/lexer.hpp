#pragma once

#include "token.hpp"

#include <string>
#include <vector>

namespace mc {

class Lexer {
public:
  explicit Lexer(std::string source) : source_(std::move(source)) {}
  std::vector<Token> tokenize();

private:
  char peek(int offset = 0) const;
  char advance();
  bool match(char expected);
  bool is_at_end() const;
  void skip_whitespace_and_comments();

  Token make_token(TokenType type, std::string lexeme, int line, int col) const;

  std::string source_;
  size_t pos_ = 0;
  int line_ = 1;
  int col_ = 1;
};

} // namespace mc
