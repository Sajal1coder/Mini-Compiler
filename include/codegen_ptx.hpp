#pragma once

#include "ir.hpp"

#include <string>

namespace mc {

class PTXCodegen {
public:
  std::string generate(const IRProgram& program) const;
};

} // namespace mc
