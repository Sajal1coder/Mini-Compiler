#include "ast.hpp"

#include <sstream>

namespace mc {

namespace {

void indent(std::ostringstream& os, int d) {
  for (int i = 0; i < d; ++i) os << "  ";
}

void dump_expr(std::ostringstream& os, const Expr& e, int d) {
  if (auto* n = dynamic_cast<const NumberExpr*>(&e)) {
    indent(os, d); os << "Number(" << n->value << ")\n";
  } else if (auto* v = dynamic_cast<const VarExpr*>(&e)) {
    indent(os, d); os << "Var(" << v->name << ")\n";
  } else if (auto* b = dynamic_cast<const BinaryExpr*>(&e)) {
    indent(os, d); os << "Binary(" << b->op << ")\n";
    dump_expr(os, *b->lhs, d + 1);
    dump_expr(os, *b->rhs, d + 1);
  } else if (auto* c = dynamic_cast<const CallExpr*>(&e)) {
    indent(os, d); os << "Call(" << c->callee << ")\n";
    for (const auto& a : c->args) dump_expr(os, *a, d + 1);
  }
}

void dump_stmt(std::ostringstream& os, const Stmt& s, int d) {
  if (auto* b = dynamic_cast<const BlockStmt*>(&s)) {
    indent(os, d); os << "Block\n";
    for (const auto& st : b->statements) dump_stmt(os, *st, d + 1);
  } else if (auto* v = dynamic_cast<const VarDeclStmt*>(&s)) {
    indent(os, d); os << "VarDecl(" << v->name << ")\n";
    if (v->init) dump_expr(os, *v->init, d + 1);
  } else if (auto* a = dynamic_cast<const AssignStmt*>(&s)) {
    indent(os, d); os << "Assign(" << a->name << ")\n";
    dump_expr(os, *a->value, d + 1);
  } else if (auto* e = dynamic_cast<const ExprStmt*>(&s)) {
    indent(os, d); os << "ExprStmt\n";
    dump_expr(os, *e->expr, d + 1);
  } else if (auto* i = dynamic_cast<const IfStmt*>(&s)) {
    indent(os, d); os << "If\n";
    dump_expr(os, *i->cond, d + 1);
    dump_stmt(os, *i->then_branch, d + 1);
    if (i->else_branch) dump_stmt(os, *i->else_branch, d + 1);
  } else if (auto* w = dynamic_cast<const WhileStmt*>(&s)) {
    indent(os, d); os << "While\n";
    dump_expr(os, *w->cond, d + 1);
    dump_stmt(os, *w->body, d + 1);
  } else if (auto* f = dynamic_cast<const ForStmt*>(&s)) {
    indent(os, d); os << "For\n";
    if (f->init) dump_stmt(os, *f->init, d + 1);
    if (f->cond) dump_expr(os, *f->cond, d + 1);
    if (f->step) dump_stmt(os, *f->step, d + 1);
    dump_stmt(os, *f->body, d + 1);
  } else if (auto* r = dynamic_cast<const ReturnStmt*>(&s)) {
    indent(os, d); os << "Return\n";
    if (r->value) dump_expr(os, *r->value, d + 1);
  }
}

} // namespace

std::string dump_ast(const Program& p) {
  std::ostringstream os;
  os << "Program\n";
  for (const auto& fn : p.functions) {
    os << "  Function(" << fn->name << ")\n";
    dump_stmt(os, *fn->body, 2);
  }
  return os.str();
}

} // namespace mc
