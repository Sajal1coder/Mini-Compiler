#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace mc {

enum class TypeKind { Int, Float, Void };

struct ASTNode {
  virtual ~ASTNode() = default;
};

struct Expr : ASTNode {
  TypeKind type = TypeKind::Int;
  virtual ~Expr() = default;
};

struct NumberExpr : Expr {
  int value;
  explicit NumberExpr(int v) : value(v) {}
};

struct VarExpr : Expr {
  std::string name;
  explicit VarExpr(std::string n) : name(std::move(n)) {}
};

struct BinaryExpr : Expr {
  std::string op;
  std::unique_ptr<Expr> lhs;
  std::unique_ptr<Expr> rhs;
  BinaryExpr(std::string op, std::unique_ptr<Expr> lhs, std::unique_ptr<Expr> rhs)
      : op(std::move(op)), lhs(std::move(lhs)), rhs(std::move(rhs)) {}
};

struct CallExpr : Expr {
  std::string callee;
  std::vector<std::unique_ptr<Expr>> args;
  CallExpr(std::string c, std::vector<std::unique_ptr<Expr>> a)
      : callee(std::move(c)), args(std::move(a)) {}
};

struct Stmt : ASTNode {
  virtual ~Stmt() = default;
};

struct BlockStmt : Stmt {
  std::vector<std::unique_ptr<Stmt>> statements;
};

struct ExprStmt : Stmt {
  std::unique_ptr<Expr> expr;
  explicit ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

struct VarDeclStmt : Stmt {
  TypeKind type;
  std::string name;
  std::unique_ptr<Expr> init;
  VarDeclStmt(TypeKind t, std::string n, std::unique_ptr<Expr> i)
      : type(t), name(std::move(n)), init(std::move(i)) {}
};

struct AssignStmt : Stmt {
  std::string name;
  std::unique_ptr<Expr> value;
  AssignStmt(std::string n, std::unique_ptr<Expr> v)
      : name(std::move(n)), value(std::move(v)) {}
};

struct IfStmt : Stmt {
  std::unique_ptr<Expr> cond;
  std::unique_ptr<Stmt> then_branch;
  std::unique_ptr<Stmt> else_branch;
};

struct WhileStmt : Stmt {
  std::unique_ptr<Expr> cond;
  std::unique_ptr<Stmt> body;
};

struct ForStmt : Stmt {
  std::unique_ptr<Stmt> init;
  std::unique_ptr<Expr> cond;
  std::unique_ptr<Stmt> step;
  std::unique_ptr<Stmt> body;
};

struct ReturnStmt : Stmt {
  std::unique_ptr<Expr> value;
  explicit ReturnStmt(std::unique_ptr<Expr> v) : value(std::move(v)) {}
};

struct Param {
  TypeKind type;
  std::string name;
};

struct Function : ASTNode {
  TypeKind return_type;
  std::string name;
  std::vector<Param> params;
  std::unique_ptr<BlockStmt> body;
};

struct Program : ASTNode {
  std::vector<std::unique_ptr<Function>> functions;
};

std::string dump_ast(const Program& p);

} // namespace mc
