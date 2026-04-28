#pragma once

#include "ir.hpp"

namespace mc {

class IROptimizer {
public:
  void run(IRProgram& program, int level);

private:
  void constant_folding(IRFunction& fn);
  void constant_propagation(IRFunction& fn);
  void dead_code_elim(IRFunction& fn);
  void strength_reduction(IRFunction& fn);
  void common_subexpr_elim(IRFunction& fn);
};

} // namespace mc
