#include "semantic.hpp"

namespace mc {

void SemanticAnalyzer::enter_scope() { scopes_.push_back({}); }
void SemanticAnalyzer::leave_scope() { scopes_.pop_back(); }

void SemanticAnalyzer::declare_var(const std::string& name, TypeKind type) {
  auto& s = scopes_.back();
  if (s.count(name)) throw SemanticError("Duplicate declaration: " + name);
  s[name] = type;
}

TypeKind SemanticAnalyzer::lookup_var(const std::string& name) const {
  for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
    auto f = it->find(name);
    if (f != it->end()) return f->second;
  }
  throw SemanticError("Undeclared variable: " + name);
}

void SemanticAnalyzer::analyze(Program& program) {
  functions_.clear();
  for (const auto& fn : program.functions) {
    if (functions_.count(fn->name)) throw SemanticError("Duplicate function: " + fn->name);
    FunctionSig sig{fn->return_type, {}};
    for (const auto& p : fn->params) sig.params.push_back(p.type);
    functions_[fn->name] = sig;
  }
  for (auto& fn : program.functions) visit_function(*fn);
}

void SemanticAnalyzer::visit_function(Function& fn) {
  enter_scope();
  current_return_ = fn.return_type;
  for (const auto& p : fn.params) declare_var(p.name, p.type);
  visit_stmt(*fn.body);
  leave_scope();
}

void SemanticAnalyzer::visit_stmt(Stmt& stmt) {
  if (auto* b = dynamic_cast<BlockStmt*>(&stmt)) {
    enter_scope();
    for (auto& s : b->statements) visit_stmt(*s);
    leave_scope();
  } else if (auto* v = dynamic_cast<VarDeclStmt*>(&stmt)) {
    if (v->init && visit_expr(*v->init) != v->type) throw SemanticError("Type mismatch in init for " + v->name);
    declare_var(v->name, v->type);
  } else if (auto* a = dynamic_cast<AssignStmt*>(&stmt)) {
    auto t = lookup_var(a->name);
    if (visit_expr(*a->value) != t) throw SemanticError("Type mismatch in assignment to " + a->name);
  } else if (auto* e = dynamic_cast<ExprStmt*>(&stmt)) {
    visit_expr(*e->expr);
  } else if (auto* i = dynamic_cast<IfStmt*>(&stmt)) {
    if (visit_expr(*i->cond) != TypeKind::Int) throw SemanticError("if condition must be int");
    visit_stmt(*i->then_branch);
    if (i->else_branch) visit_stmt(*i->else_branch);
  } else if (auto* w = dynamic_cast<WhileStmt*>(&stmt)) {
    if (visit_expr(*w->cond) != TypeKind::Int) throw SemanticError("while condition must be int");
    visit_stmt(*w->body);
  } else if (auto* f = dynamic_cast<ForStmt*>(&stmt)) {
    enter_scope();
    if (f->init) visit_stmt(*f->init);
    if (f->cond) visit_expr(*f->cond);
    if (f->step) visit_stmt(*f->step);
    visit_stmt(*f->body);
    leave_scope();
  } else if (auto* r = dynamic_cast<ReturnStmt*>(&stmt)) {
    if (r->value && visit_expr(*r->value) != current_return_) throw SemanticError("Return type mismatch");
  }
}

TypeKind SemanticAnalyzer::visit_expr(Expr& expr) {
  if (auto* n = dynamic_cast<NumberExpr*>(&expr)) {
    (void)n;
    expr.type = TypeKind::Int;
  } else if (auto* v = dynamic_cast<VarExpr*>(&expr)) {
    expr.type = lookup_var(v->name);
  } else if (auto* b = dynamic_cast<BinaryExpr*>(&expr)) {
    auto lt = visit_expr(*b->lhs);
    auto rt = visit_expr(*b->rhs);
    if (lt != rt) throw SemanticError("Binary operands type mismatch");
    if (b->op == "==" || b->op == "!=" || b->op == "<" || b->op == ">" || b->op == "<=" || b->op == ">=") {
      expr.type = TypeKind::Int;
    } else {
      expr.type = lt;
    }
  } else if (auto* c = dynamic_cast<CallExpr*>(&expr)) {
    auto f = functions_.find(c->callee);
    if (f == functions_.end()) throw SemanticError("Unknown function: " + c->callee);
    if (f->second.params.size() != c->args.size()) throw SemanticError("Arity mismatch for function: " + c->callee);
    for (size_t i = 0; i < c->args.size(); ++i) {
      if (visit_expr(*c->args[i]) != f->second.params[i]) throw SemanticError("Argument type mismatch");
    }
    expr.type = f->second.ret;
  }
  return expr.type;
}

} // namespace mc
