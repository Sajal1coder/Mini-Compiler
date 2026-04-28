#pragma once

#include "ir.hpp"

#include <string>
#include <unordered_map>

namespace mc {

struct AllocationResult {
  std::unordered_map<std::string, std::string> reg_for;
};

class LinearScanRegAlloc {
public:
  explicit LinearScanRegAlloc(int max_regs = 16) : max_regs_(max_regs) {}
  AllocationResult allocate(const IRFunction& fn) const;

private:
  int max_regs_;
};

} // namespace mc
