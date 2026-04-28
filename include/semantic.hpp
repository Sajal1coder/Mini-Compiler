#pragma once

#include "ast.hpp"

#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace mc {

class SemanticError : public std::runtime_error {
public:
  explicit SemanticError(const std::string& msg) : std::runtime_error(msg) {}
};

class SemanticAnalyzer {
public:
  void analyze(Program& program);

private:
  struct FunctionSig {
    TypeKind ret;
    std::vector<TypeKind> params;
  };

  void visit_function(Function& fn);
  void visit_stmt(Stmt& stmt);
  TypeKind visit_expr(Expr& expr);

  void enter_scope();
  void leave_scope();
  void declare_var(const std::string& name, TypeKind type);
  TypeKind lookup_var(const std::string& name) const;

  std::unordered_map<std::string, FunctionSig> functions_;
  std::vector<std::unordered_map<std::string, TypeKind>> scopes_;
  TypeKind current_return_ = TypeKind::Int;
};

} // namespace mc
