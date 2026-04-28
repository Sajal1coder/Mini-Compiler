#include "ir.hpp"
#include "optimizer.hpp"

#include <cassert>

int main() {
  mc::IRFunction fn;
  fn.name = "main";
  fn.insts.push_back({mc::IROp::CONST, "t1", "2", "", "", "", {}});
  fn.insts.push_back({mc::IROp::CONST, "t2", "3", "", "", "", {}});
  fn.insts.push_back({mc::IROp::ADD, "t3", "t1", "t2", "", "", {}});

  mc::IRProgram p;
  p.functions.push_back(fn);
  mc::IROptimizer opt;
  opt.run(p, 1);
  assert(p.functions[0].insts[2].op == mc::IROp::CONST);
  assert(p.functions[0].insts[2].a == "5");
  return 0;
}
