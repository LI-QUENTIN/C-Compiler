#include "control_flow.hpp"

#include "common.hpp"

IR::Code Module::get_ir() const {
  IR::Code code;

  for (const auto &gv : global_vars) {
    code.push_back(gv);
  }
  
  for (const auto &func : functions) {
    for (const auto &block : func->blocks) {
      std::copy(block->ir_code.begin(), block->ir_code.end(),
                std::back_inserter(code));
    }
  }
  return code;
}

int Function::alloc_temp(int size) {
  int offset = temp_stack_size;
  temp_stack_size += size;
  return offset;
}

int Function::alloc_reg(int size) {
  int offset = reg_stack_size;
  reg_stack_size += size;
  return offset;
}
