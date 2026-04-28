#pragma once

#include "ast.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace mc {

enum class IROp {
  CONST,
  ADD,
  SUB,
  MUL,
  DIV,
  MOD,
  CMP_EQ,
  CMP_NE,
  CMP_LT,
  CMP_GT,
  CMP_LE,
  CMP_GE,
  LOAD,
  STORE,
  MOV,
  JMP,
  BRANCH,
  LABEL,
  RET,
  CALL
};

struct IRInst {
  IROp op;
  std::string dst;
  std::string a;
  std::string b;
  std::string label_true;
  std::string label_false;
  std::vector<std::string> args;
};

struct IRFunction {
  std::string name;
  std::vector<std::string> params;
  std::vector<IRInst> insts;
};

struct IRProgram {
  std::vector<IRFunction> functions;
};

class IRBuilder {
public:
  IRProgram build(const Program& program);

private:
  IRFunction fn_;
  int temp_id_ = 0;
  int label_id_ = 0;

  std::string next_temp();
  std::string next_label(const std::string& prefix);

  std::string gen_expr(const Expr& expr);
  void gen_stmt(const Stmt& stmt);
  void gen_block(const BlockStmt& block);
};

std::string dump_ir(const IRProgram& p);

} // namespace mc
