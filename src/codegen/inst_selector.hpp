#ifndef CODEGEN_INST_SELECTOR_HPP
#define CODEGEN_INST_SELECTOR_HPP

class ASMEmitter;

#include "analysis/control_flow.hpp"
#include "asm.hpp"
#include "ir/ir.hpp"
#include <unordered_map>

class InstSelector {
 public:
  void select(Module &mod);

 private:
  std::string func_name;
  FunctionPtr current_func;
  int arg_index = 0;
  std::unordered_map<std::string,int> var_offset;
  std::unordered_map<std::string, std::string> vreg_map;
  const std::string &vname(const std::string &ir_name) {
    auto it = vreg_map.find(ir_name);
    if (it == vreg_map.end()) {
      // 给 IR 临时变量加个前缀，避免与物理冲突
      std::string name = "v_" + ir_name;
      vreg_map[ir_name] = name;
      return vreg_map[ir_name];
    }
    return it->second;
  }
  void select(FunctionPtr &func);
  ASM::Code select(const IR::Code &ir_code);
  ASM::Code select(const IR::NodePtr &node);
  ASM::Code selectLoadImm(const IR::LoadImmPtr &node);
  ASM::Code selectAssign(const IR::AssignPtr &node);
  ASM::Code selectBinary(const IR::BinaryPtr &node);
  ASM::Code selectUnary(const IR::UnaryPtr &node);
  ASM::Code selectLabel(const IR::LabelPtr &node);
  ASM::Code selectGoto(const IR::GotoPtr &node);
  ASM::Code selectFunction(const IR::FunctionPtr &node);
  ASM::Code selectCall(const IR::CallPtr &node);
  ASM::Code selectArg(const IR::ArgPtr &node);
  ASM::Code selectReturn(const IR::ReturnPtr &node);
  ASM::Code selectCondGoto(const IR::CondGotoPtr &node);
  ASM::Code selectStore(const IR::StorePtr &node);
  ASM::Code selectLoad(const IR::LoadPtr &node);
  ASM::Code selectDec(const IR::DecPtr &node);
  ASM::Code selectGlobalVar(const IR::GlobalVarPtr &node);
  ASM::Code selectAddrOf(const IR::AddrOfPtr &node);
  ASM::Code selectParam(const IR::ParamPtr & /*node*/);
};

#endif  // CODEGEN_INST_SELECTOR_HPP