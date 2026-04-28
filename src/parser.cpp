#include "parser.hpp"

#include <stdexcept>

namespace mc {

const Token& Parser::peek(int offset) const { return tokens_[pos_ + offset]; }
bool Parser::check(TokenType type) const { return !is_at_end() && peek().type == type; }
bool Parser::is_at_end() const { return peek().type == TokenType::End; }
const Token& Parser::advance() { if (!is_at_end()) ++pos_; return tokens_[pos_ - 1]; }
bool Parser::match(TokenType type) { if (check(type)) { advance(); return true; } return false; }
const Token& Parser::expect(TokenType type, const char* message) {
  if (!check(type)) throw std::runtime_error(message);
  return advance();
}

TypeKind Parser::parse_type() {
  if (match(TokenType::KwInt)) return TypeKind::Int;
  if (match(TokenType::KwFloat)) return TypeKind::Float;
  throw std::runtime_error("Expected type");
}

Program Parser::parse_program() {
  Program p;
  while (!is_at_end()) p.functions.push_back(parse_function());
  return p;
}

std::unique_ptr<Function> Parser::parse_function() {
  auto fn = std::make_unique<Function>();
  fn->return_type = parse_type();
  fn->name = expect(TokenType::Identifier, "Expected function name").lexeme;
  expect(TokenType::LParen, "Expected '('");
  if (!check(TokenType::RParen)) {
    do {
      TypeKind t = parse_type();
      std::string n = expect(TokenType::Identifier, "Expected parameter name").lexeme;
      fn->params.push_back({t, n});
    } while (match(TokenType::Comma));
  }
  expect(TokenType::RParen, "Expected ')'");
  fn->body = parse_block();
  return fn;
}

std::unique_ptr<BlockStmt> Parser::parse_block() {
  expect(TokenType::LBrace, "Expected '{'");
  auto b = std::make_unique<BlockStmt>();
  while (!check(TokenType::RBrace) && !is_at_end()) b->statements.push_back(parse_statement());
  expect(TokenType::RBrace, "Expected '}'");
  return b;
}

std::unique_ptr<Stmt> Parser::parse_if() {
  expect(TokenType::LParen, "Expected '('");
  auto cond = parse_expression();
  expect(TokenType::RParen, "Expected ')'");
  auto stmt = std::make_unique<IfStmt>();
  stmt->cond = std::move(cond);
  stmt->then_branch = parse_statement();
  if (match(TokenType::KwElse)) stmt->else_branch = parse_statement();
  return stmt;
}

std::unique_ptr<Stmt> Parser::parse_while() {
  expect(TokenType::LParen, "Expected '('");
  auto cond = parse_expression();
  expect(TokenType::RParen, "Expected ')'");
  auto w = std::make_unique<WhileStmt>();
  w->cond = std::move(cond);
  w->body = parse_statement();
  return w;
}

std::unique_ptr<Stmt> Parser::parse_for() {
  expect(TokenType::LParen, "Expected '('");
  auto f = std::make_unique<ForStmt>();
  if (!check(TokenType::Semicolon)) {
    if (check(TokenType::KwInt) || check(TokenType::KwFloat)) {
      auto t = parse_type();
      f->init = parse_vardecl(t);
    } else {
      auto init_expr = parse_expression();
      expect(TokenType::Semicolon, "Expected ';'");
      f->init = std::make_unique<ExprStmt>(std::move(init_expr));
    }
  } else {
    advance();
  }
  if (!check(TokenType::Semicolon)) f->cond = parse_expression();
  expect(TokenType::Semicolon, "Expected ';'");
  if (!check(TokenType::RParen)) {
    auto step_expr = parse_expression();
    f->step = std::make_unique<ExprStmt>(std::move(step_expr));
  }
  expect(TokenType::RParen, "Expected ')'");
  f->body = parse_statement();
  return f;
}

std::unique_ptr<Stmt> Parser::parse_return() {
  if (check(TokenType::Semicolon)) {
    advance();
    return std::make_unique<ReturnStmt>(nullptr);
  }
  auto v = parse_expression();
  expect(TokenType::Semicolon, "Expected ';'");
  return std::make_unique<ReturnStmt>(std::move(v));
}

std::unique_ptr<Stmt> Parser::parse_vardecl(TypeKind type) {
  std::string name = expect(TokenType::Identifier, "Expected variable name").lexeme;
  std::unique_ptr<Expr> init;
  if (match(TokenType::Assign)) init = parse_expression();
  expect(TokenType::Semicolon, "Expected ';'");
  return std::make_unique<VarDeclStmt>(type, name, std::move(init));
}

std::unique_ptr<Stmt> Parser::parse_statement() {
  if (check(TokenType::LBrace)) return parse_block();
  if (match(TokenType::KwIf)) return parse_if();
  if (match(TokenType::KwWhile)) return parse_while();
  if (match(TokenType::KwFor)) return parse_for();
  if (match(TokenType::KwReturn)) return parse_return();
  if (check(TokenType::KwInt) || check(TokenType::KwFloat)) return parse_vardecl(parse_type());

  auto expr = parse_expression();
  if (auto* b = dynamic_cast<BinaryExpr*>(expr.get()); b && b->op == "=") {
    auto* lhs = dynamic_cast<VarExpr*>(b->lhs.get());
    if (!lhs) throw std::runtime_error("Assignment target must be variable");
    auto val = std::move(b->rhs);
    expect(TokenType::Semicolon, "Expected ';'");
    return std::make_unique<AssignStmt>(lhs->name, std::move(val));
  }
  expect(TokenType::Semicolon, "Expected ';'");
  return std::make_unique<ExprStmt>(std::move(expr));
}

std::unique_ptr<Expr> Parser::parse_expression() { return parse_assignment_expr(); }

std::unique_ptr<Expr> Parser::parse_assignment_expr() {
  auto lhs = parse_equality();
  if (match(TokenType::Assign)) {
    auto rhs = parse_assignment_expr();
    return std::make_unique<BinaryExpr>("=", std::move(lhs), std::move(rhs));
  }
  return lhs;
}

std::unique_ptr<Expr> Parser::parse_equality() {
  auto expr = parse_comparison();
  while (match(TokenType::Eq) || match(TokenType::Ne)) {
    auto op = tokens_[pos_ - 1].lexeme;
    auto rhs = parse_comparison();
    expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(rhs));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::parse_comparison() {
  auto expr = parse_term();
  while (match(TokenType::Lt) || match(TokenType::Gt) || match(TokenType::Le) || match(TokenType::Ge)) {
    auto op = tokens_[pos_ - 1].lexeme;
    auto rhs = parse_term();
    expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(rhs));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::parse_term() {
  auto expr = parse_factor();
  while (match(TokenType::Plus) || match(TokenType::Minus)) {
    auto op = tokens_[pos_ - 1].lexeme;
    auto rhs = parse_factor();
    expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(rhs));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::parse_factor() {
  auto expr = parse_unary();
  while (match(TokenType::Star) || match(TokenType::Slash) || match(TokenType::Percent)) {
    auto op = tokens_[pos_ - 1].lexeme;
    auto rhs = parse_unary();
    expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(rhs));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::parse_unary() {
  if (match(TokenType::Minus)) {
    auto rhs = parse_unary();
    return std::make_unique<BinaryExpr>("-", std::make_unique<NumberExpr>(0), std::move(rhs));
  }
  return parse_primary();
}

std::unique_ptr<Expr> Parser::parse_primary() {
  if (match(TokenType::Number)) return std::make_unique<NumberExpr>(std::stoi(tokens_[pos_ - 1].lexeme));
  if (match(TokenType::Identifier)) {
    std::string name = tokens_[pos_ - 1].lexeme;
    if (match(TokenType::LParen)) {
      std::vector<std::unique_ptr<Expr>> args;
      if (!check(TokenType::RParen)) {
        do { args.push_back(parse_expression()); } while (match(TokenType::Comma));
      }
      expect(TokenType::RParen, "Expected ')'");
      return std::make_unique<CallExpr>(name, std::move(args));
    }
    return std::make_unique<VarExpr>(name);
  }
  if (match(TokenType::LParen)) {
    auto e = parse_expression();
    expect(TokenType::RParen, "Expected ')'");
    return e;
  }
  throw std::runtime_error("Expected expression");
}

} // namespace mc
