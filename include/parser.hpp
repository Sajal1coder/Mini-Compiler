#pragma once

#include "ast.hpp"
#include "token.hpp"

#include <vector>

namespace mc {

class Parser {
public:
  explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
  Program parse_program();

private:
  const Token& peek(int offset = 0) const;
  bool check(TokenType type) const;
  bool match(TokenType type);
  const Token& advance();
  const Token& expect(TokenType type, const char* message);
  bool is_at_end() const;

  std::unique_ptr<Function> parse_function();
  TypeKind parse_type();
  std::unique_ptr<BlockStmt> parse_block();
  std::unique_ptr<Stmt> parse_statement();
  std::unique_ptr<Stmt> parse_if();
  std::unique_ptr<Stmt> parse_while();
  std::unique_ptr<Stmt> parse_for();
  std::unique_ptr<Stmt> parse_return();
  std::unique_ptr<Stmt> parse_vardecl(TypeKind type);

  std::unique_ptr<Expr> parse_expression();
  std::unique_ptr<Expr> parse_assignment_expr();
  std::unique_ptr<Expr> parse_equality();
  std::unique_ptr<Expr> parse_comparison();
  std::unique_ptr<Expr> parse_term();
  std::unique_ptr<Expr> parse_factor();
  std::unique_ptr<Expr> parse_unary();
  std::unique_ptr<Expr> parse_primary();

  std::vector<Token> tokens_;
  size_t pos_ = 0;
};

} // namespace mc
