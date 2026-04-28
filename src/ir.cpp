#include "ir.hpp"

#include <sstream>
#include <stdexcept>

namespace mc {

std::string IRBuilder::next_temp() { return "t" + std::to_string(++temp_id_); }
std::string IRBuilder::next_label(const std::string& p) { return p + "_" + std::to_string(++label_id_); }

std::string IRBuilder::gen_expr(const Expr& expr) {
  if (auto* n = dynamic_cast<const NumberExpr*>(&expr)) {
    auto t = next_temp();
    fn_.insts.push_back({IROp::CONST, t, std::to_string(n->value), "", "", "", {}});
    return t;
  }
  if (auto* v = dynamic_cast<const VarExpr*>(&expr)) {
    auto t = next_temp();
    fn_.insts.push_back({IROp::LOAD, t, v->name, "", "", "", {}});
    return t;
  }
  if (auto* c = dynamic_cast<const CallExpr*>(&expr)) {
    auto t = next_temp();
    std::vector<std::string> args;
    for (const auto& a : c->args) args.push_back(gen_expr(*a));
    fn_.insts.push_back({IROp::CALL, t, c->callee, "", "", "", args});
    return t;
  }
  auto* b = dynamic_cast<const BinaryExpr*>(&expr);
  if (!b) throw std::runtime_error("Unsupported expr");
  auto l = gen_expr(*b->lhs);
  auto r = gen_expr(*b->rhs);
  auto t = next_temp();
  IROp op = IROp::ADD;
  if (b->op == "+") op = IROp::ADD;
  else if (b->op == "-") op = IROp::SUB;
  else if (b->op == "*") op = IROp::MUL;
  else if (b->op == "/") op = IROp::DIV;
  else if (b->op == "%") op = IROp::MOD;
  else if (b->op == "==") op = IROp::CMP_EQ;
  else if (b->op == "!=") op = IROp::CMP_NE;
  else if (b->op == "<") op = IROp::CMP_LT;
  else if (b->op == ">") op = IROp::CMP_GT;
  else if (b->op == "<=") op = IROp::CMP_LE;
  else if (b->op == ">=") op = IROp::CMP_GE;
  else throw std::runtime_error("Unsupported binary op");
  fn_.insts.push_back({op, t, l, r, "", "", {}});
  return t;
}

void IRBuilder::gen_block(const BlockStmt& block) {
  for (const auto& s : block.statements) gen_stmt(*s);
}

void IRBuilder::gen_stmt(const Stmt& stmt) {
  if (auto* b = dynamic_cast<const BlockStmt*>(&stmt)) {
    gen_block(*b);
  } else if (auto* v = dynamic_cast<const VarDeclStmt*>(&stmt)) {
    if (v->init) {
      auto t = gen_expr(*v->init);
      fn_.insts.push_back({IROp::STORE, v->name, t, "", "", "", {}});
    }
  } else if (auto* a = dynamic_cast<const AssignStmt*>(&stmt)) {
    auto t = gen_expr(*a->value);
    fn_.insts.push_back({IROp::STORE, a->name, t, "", "", "", {}});
  } else if (auto* e = dynamic_cast<const ExprStmt*>(&stmt)) {
    (void)gen_expr(*e->expr);
  } else if (auto* i = dynamic_cast<const IfStmt*>(&stmt)) {
    auto cond = gen_expr(*i->cond);
    auto l_then = next_label("then");
    auto l_else = next_label("else");
    auto l_end = next_label("endif");
    fn_.insts.push_back({IROp::BRANCH, "", cond, "", l_then, l_else, {}});
    fn_.insts.push_back({IROp::LABEL, l_then, "", "", "", "", {}});
    gen_stmt(*i->then_branch);
    fn_.insts.push_back({IROp::JMP, l_end, "", "", "", "", {}});
    fn_.insts.push_back({IROp::LABEL, l_else, "", "", "", "", {}});
    if (i->else_branch) gen_stmt(*i->else_branch);
    fn_.insts.push_back({IROp::LABEL, l_end, "", "", "", "", {}});
  } else if (auto* w = dynamic_cast<const WhileStmt*>(&stmt)) {
    auto l_cond = next_label("while_cond");
    auto l_body = next_label("while_body");
    auto l_end = next_label("while_end");
    fn_.insts.push_back({IROp::LABEL, l_cond, "", "", "", "", {}});
    auto cond = gen_expr(*w->cond);
    fn_.insts.push_back({IROp::BRANCH, "", cond, "", l_body, l_end, {}});
    fn_.insts.push_back({IROp::LABEL, l_body, "", "", "", "", {}});
    gen_stmt(*w->body);
    fn_.insts.push_back({IROp::JMP, l_cond, "", "", "", "", {}});
    fn_.insts.push_back({IROp::LABEL, l_end, "", "", "", "", {}});
  } else if (auto* f = dynamic_cast<const ForStmt*>(&stmt)) {
    if (f->init) gen_stmt(*f->init);
    auto l_cond = next_label("for_cond");
    auto l_body = next_label("for_body");
    auto l_step = next_label("for_step");
    auto l_end = next_label("for_end");
    fn_.insts.push_back({IROp::LABEL, l_cond, "", "", "", "", {}});
    std::string cond = f->cond ? gen_expr(*f->cond) : "";
    if (f->cond) fn_.insts.push_back({IROp::BRANCH, "", cond, "", l_body, l_end, {}});
    else fn_.insts.push_back({IROp::JMP, l_body, "", "", "", "", {}});
    fn_.insts.push_back({IROp::LABEL, l_body, "", "", "", "", {}});
    gen_stmt(*f->body);
    fn_.insts.push_back({IROp::LABEL, l_step, "", "", "", "", {}});
    if (f->step) gen_stmt(*f->step);
    fn_.insts.push_back({IROp::JMP, l_cond, "", "", "", "", {}});
    fn_.insts.push_back({IROp::LABEL, l_end, "", "", "", "", {}});
  } else if (auto* r = dynamic_cast<const ReturnStmt*>(&stmt)) {
    std::string v = r->value ? gen_expr(*r->value) : "";
    fn_.insts.push_back({IROp::RET, "", v, "", "", "", {}});
  }
}

IRProgram IRBuilder::build(const Program& program) {
  IRProgram p;
  for (const auto& fn : program.functions) {
    fn_ = IRFunction{};
    fn_.name = fn->name;
    temp_id_ = 0;
    label_id_ = 0;
    for (const auto& param : fn->params) fn_.params.push_back(param.name);
    gen_block(*fn->body);
    p.functions.push_back(fn_);
  }
  return p;
}

static std::string op_to_s(IROp op) {
  switch (op) {
  case IROp::CONST: return "const";
  case IROp::ADD: return "add";
  case IROp::SUB: return "sub";
  case IROp::MUL: return "mul";
  case IROp::DIV: return "div";
  case IROp::MOD: return "mod";
  case IROp::CMP_EQ: return "cmp_eq";
  case IROp::CMP_NE: return "cmp_ne";
  case IROp::CMP_LT: return "cmp_lt";
  case IROp::CMP_GT: return "cmp_gt";
  case IROp::CMP_LE: return "cmp_le";
  case IROp::CMP_GE: return "cmp_ge";
  case IROp::LOAD: return "load";
  case IROp::STORE: return "store";
  case IROp::MOV: return "mov";
  case IROp::JMP: return "jmp";
  case IROp::BRANCH: return "br";
  case IROp::LABEL: return "label";
  case IROp::RET: return "ret";
  case IROp::CALL: return "call";
  }
  return "?";
}

std::string dump_ir(const IRProgram& p) {
  std::ostringstream os;
  for (const auto& fn : p.functions) {
    os << "function " << fn.name << "\n";
    for (const auto& i : fn.insts) {
      if (i.op == IROp::LABEL) { os << i.dst << ":\n"; continue; }
      os << "  " << op_to_s(i.op) << " ";
      if (!i.dst.empty()) os << i.dst << " ";
      if (!i.a.empty()) os << i.a << " ";
      if (!i.b.empty()) os << i.b << " ";
      if (!i.label_true.empty() || !i.label_false.empty()) os << i.label_true << " " << i.label_false;
      os << "\n";
    }
  }
  return os.str();
}

} // namespace mc
