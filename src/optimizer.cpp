#include "optimizer.hpp"

#include <cstdlib>
#include <algorithm>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace mc {

namespace {
std::optional<int> as_const(const std::unordered_map<std::string, int>& c, const std::string& v) {
  if (v.empty()) return std::nullopt;
  if (v[0] == '-' || (v[0] >= '0' && v[0] <= '9')) {
    char* end = nullptr;
    long n = std::strtol(v.c_str(), &end, 10);
    if (*end == '\0') return static_cast<int>(n);
  }
  auto it = c.find(v);
  if (it != c.end()) return it->second;
  return std::nullopt;
}
}

void IROptimizer::run(IRProgram& program, int level) {
  for (auto& fn : program.functions) {
    if (level >= 1) {
      constant_folding(fn);
      constant_propagation(fn);
      strength_reduction(fn);
    }
    if (level >= 2) {
      common_subexpr_elim(fn);
      dead_code_elim(fn);
    }
  }
}

void IROptimizer::constant_folding(IRFunction& fn) {
  std::unordered_map<std::string, int> consts;
  for (auto& i : fn.insts) {
    if (i.op == IROp::CONST) {
      consts[i.dst] = std::stoi(i.a);
      continue;
    }
    auto av = as_const(consts, i.a);
    auto bv = as_const(consts, i.b);
    auto fold = [&](int r) {
      i.op = IROp::CONST;
      i.a = std::to_string(r);
      i.b.clear();
      consts[i.dst] = r;
    };
    if (av && bv) {
      switch (i.op) {
      case IROp::ADD: fold(*av + *bv); break;
      case IROp::SUB: fold(*av - *bv); break;
      case IROp::MUL: fold(*av * *bv); break;
      case IROp::DIV: if (*bv != 0) fold(*av / *bv); break;
      case IROp::MOD: if (*bv != 0) fold(*av % *bv); break;
      case IROp::CMP_EQ: fold(*av == *bv); break;
      case IROp::CMP_NE: fold(*av != *bv); break;
      case IROp::CMP_LT: fold(*av < *bv); break;
      case IROp::CMP_GT: fold(*av > *bv); break;
      case IROp::CMP_LE: fold(*av <= *bv); break;
      case IROp::CMP_GE: fold(*av >= *bv); break;
      default: break;
      }
    }
  }
}

void IROptimizer::constant_propagation(IRFunction& fn) {
  std::unordered_map<std::string, int> consts;
  for (auto& i : fn.insts) {
    if (i.op == IROp::CONST) consts[i.dst] = std::stoi(i.a);
    if (auto av = as_const(consts, i.a); av) i.a = std::to_string(*av);
    if (auto bv = as_const(consts, i.b); bv) i.b = std::to_string(*bv);
    if (i.op == IROp::STORE) {
      auto v = as_const(consts, i.a);
      if (v) consts[i.dst] = *v;
    }
    if (i.op == IROp::LOAD) {
      auto it = consts.find(i.a);
      if (it != consts.end()) {
        i.op = IROp::CONST;
        i.a = std::to_string(it->second);
        i.b.clear();
        consts[i.dst] = it->second;
      }
    }
  }
}

void IROptimizer::strength_reduction(IRFunction& fn) {
  for (auto& i : fn.insts) {
    if (i.op == IROp::MUL && i.b == "2") {
      i.op = IROp::ADD;
      i.b = i.a;
    }
  }
}

void IROptimizer::common_subexpr_elim(IRFunction& fn) {
  std::unordered_map<std::string, std::string> seen;
  for (auto& i : fn.insts) {
    if (!(i.op == IROp::ADD || i.op == IROp::SUB || i.op == IROp::MUL || i.op == IROp::DIV)) continue;
    std::string key = std::to_string(static_cast<int>(i.op)) + "|" + i.a + "|" + i.b;
    auto it = seen.find(key);
    if (it != seen.end()) {
      i.op = IROp::MOV;
      i.a = it->second;
      i.b.clear();
    } else {
      seen[key] = i.dst;
    }
  }
}

void IROptimizer::dead_code_elim(IRFunction& fn) {
  std::unordered_set<std::string> live;
  std::vector<IRInst> out;
  for (int idx = static_cast<int>(fn.insts.size()) - 1; idx >= 0; --idx) {
    const auto& i = fn.insts[idx];
    bool has_side_effect = (i.op == IROp::STORE || i.op == IROp::RET || i.op == IROp::JMP || i.op == IROp::BRANCH || i.op == IROp::LABEL || i.op == IROp::CALL);
    bool needed = has_side_effect || i.dst.empty() || live.count(i.dst);
    if (needed) {
      out.push_back(i);
      if (!i.a.empty() && (i.a[0] < '0' || i.a[0] > '9') && i.a[0] != '-') live.insert(i.a);
      if (!i.b.empty() && (i.b[0] < '0' || i.b[0] > '9') && i.b[0] != '-') live.insert(i.b);
    }
  }
  std::reverse(out.begin(), out.end());
  fn.insts = std::move(out);
}

} // namespace mc
