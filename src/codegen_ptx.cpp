#include "codegen_ptx.hpp"

#include "regalloc.hpp"

#include <sstream>

namespace mc {

namespace {
const char* ptx_op(IROp op) {
  switch (op) {
  case IROp::ADD: return "add.s32";
  case IROp::SUB: return "sub.s32";
  case IROp::MUL: return "mul.lo.s32";
  case IROp::DIV: return "div.s32";
  case IROp::MOD: return "rem.s32";
  default: return "";
  }
}

const char* cmp_op(IROp op) {
  switch (op) {
  case IROp::CMP_EQ: return "eq";
  case IROp::CMP_NE: return "ne";
  case IROp::CMP_LT: return "lt";
  case IROp::CMP_GT: return "gt";
  case IROp::CMP_LE: return "le";
  case IROp::CMP_GE: return "ge";
  default: return "";
  }
}
}

std::string PTXCodegen::generate(const IRProgram& program) const {
  std::ostringstream os;
  for (const auto& fn : program.functions) {
    LinearScanRegAlloc alloc;
    auto map = alloc.allocate(fn).reg_for;
    auto reg = [&](const std::string& v) -> std::string {
      if (v.empty()) return "";
      if (std::isdigit(v[0]) || v[0] == '-') return v;
      auto it = map.find(v);
      return it == map.end() ? v : it->second;
    };

    os << ".func " << fn.name << "() {\n";
    os << "  .reg .s32 r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, r15, r16;\n";
    os << "  .reg .pred p1;\n";
    for (const auto& i : fn.insts) {
      switch (i.op) {
      case IROp::LABEL: os << i.dst << ":\n"; break;
      case IROp::CONST: os << "  mov.s32 " << reg(i.dst) << ", " << i.a << ";\n"; break;
      case IROp::LOAD: os << "  mov.s32 " << reg(i.dst) << ", " << reg(i.a) << ";\n"; break;
      case IROp::STORE: os << "  mov.s32 " << reg(i.dst) << ", " << reg(i.a) << ";\n"; break;
      case IROp::MOV: os << "  mov.s32 " << reg(i.dst) << ", " << reg(i.a) << ";\n"; break;
      case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
        os << "  " << ptx_op(i.op) << " " << reg(i.dst) << ", " << reg(i.a) << ", " << reg(i.b) << ";\n";
        break;
      case IROp::CMP_EQ: case IROp::CMP_NE: case IROp::CMP_LT: case IROp::CMP_GT: case IROp::CMP_LE: case IROp::CMP_GE:
        os << "  setp." << cmp_op(i.op) << ".s32 p1, " << reg(i.a) << ", " << reg(i.b) << ";\n";
        os << "  selp.s32 " << reg(i.dst) << ", 1, 0, p1;\n";
        break;
      case IROp::BRANCH:
        os << "  setp.ne.s32 p1, " << reg(i.a) << ", 0;\n";
        os << "  @p1 bra " << i.label_true << ";\n";
        os << "  bra " << i.label_false << ";\n";
        break;
      case IROp::JMP:
        os << "  bra " << i.dst << ";\n";
        break;
      case IROp::RET:
        if (!i.a.empty()) os << "  mov.s32 retval, " << reg(i.a) << ";\n";
        os << "  ret;\n";
        break;
      case IROp::CALL:
        os << "  // call " << i.a << "\n";
        os << "  mov.s32 " << reg(i.dst) << ", retval;\n";
        break;
      }
    }
    os << "}\n\n";
  }
  return os.str();
}

} // namespace mc
