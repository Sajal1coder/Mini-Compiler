#include "regalloc.hpp"

#include <cctype>
#include <algorithm>
#include <unordered_map>
#include <vector>

namespace mc {

AllocationResult LinearScanRegAlloc::allocate(const IRFunction& fn) const {
  std::unordered_map<std::string, int> last_use;
  auto touch = [&](const std::string& v, int idx) {
    if (v.empty() || std::isdigit(v[0]) || v[0] == '-') return;
    last_use[v] = idx;
  };
  for (int i = 0; i < static_cast<int>(fn.insts.size()); ++i) {
    touch(fn.insts[i].dst, i);
    touch(fn.insts[i].a, i);
    touch(fn.insts[i].b, i);
    for (const auto& arg : fn.insts[i].args) touch(arg, i);
  }

  std::vector<std::string> free;
  for (int i = 1; i <= max_regs_; ++i) free.push_back("r" + std::to_string(i));
  std::unordered_map<std::string, std::string> assigned;

  for (int i = 0; i < static_cast<int>(fn.insts.size()); ++i) {
    for (auto it = assigned.begin(); it != assigned.end();) {
      if (last_use[it->first] < i) {
        free.push_back(it->second);
        it = assigned.erase(it);
      } else {
        ++it;
      }
    }

    auto ensure = [&](const std::string& v) {
      if (v.empty() || std::isdigit(v[0]) || v[0] == '-') return;
      if (!assigned.count(v)) {
        if (free.empty()) assigned[v] = "spill_" + v;
        else {
          assigned[v] = free.back();
          free.pop_back();
        }
      }
    };
    ensure(fn.insts[i].a);
    ensure(fn.insts[i].b);
    ensure(fn.insts[i].dst);
    for (const auto& arg : fn.insts[i].args) ensure(arg);
  }

  return {assigned};
}

} // namespace mc
