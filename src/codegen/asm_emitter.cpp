#include "asm_emitter.hpp"

void ASMEmitter::emit(const Module &mod) {
#warning Global variables are not supported yet

  // 如果使用 Venus，添加 read 和 write 系统调用
  if (use_venus) {
    output << R"(
    .text
    .globl read
read:
    li a0, 6
    ecall
    ret

    .globl write
write:
    mv a1, a0
    li a0, 1
    ecall
    ret

)";
  }

  for (const auto &func : mod.functions) {
    emit(func);
  }
}

void ASMEmitter::emit(const FunctionPtr &func) {
  // 输出函数全局标签
  output << ".globl " << func->name << std::endl;
  reg_map = func->reg_map;     // 设置当前函数的寄存器映射
  current_func = func;         // 更新当前函数指针

  // 每个 BasicBlock 依次 emit
  for (auto &block : func->blocks) {
    emit(block);
  }
}

void ASMEmitter::emit(const BasicBlockPtr &block) {
  if (block->asm_code.empty()) return;

  // 如果这个 BasicBlock 的第一条指令是 Label，则可能是函数入口或函数出口
  {
    auto first = block->asm_code.front();
    if (auto label = std::dynamic_pointer_cast<ASM::Label>(first)) {
      // —— 函数入口：仅当标签恰好等于函数名时，才插入 prologue
      if (label->label == current_func->name) {
        // 输出函数名 label
        emit(first);

        // 计算需要为临时变量和保存寄存器分配的栈空间
        int stack_size = current_func->temp_stack_size + current_func->reg_stack_size;

        // prologue：调整 sp、保存 ra、保存 fp、更新 fp
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::ArithImm::create(ASM::Reg::sp, ASM::Reg::sp, -stack_size, ASM::ArithImm::Op::Addi)));
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::Store::create(ASM::Reg::sp, ASM::Reg::ra, 0)));
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::Store::create(ASM::Reg::sp, ASM::Reg::fp, 4)));
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::ArithImm::create(ASM::Reg::fp, ASM::Reg::sp, stack_size, ASM::ArithImm::Op::Addi)));

        // 跳过这个 label，输出本 BasicBlock 剩余指令
        auto it = block->asm_code.begin();
        if (it != block->asm_code.end()) ++it;
        for (; it != block->asm_code.end(); ++it) {
          emit(*it);
        }
        return;
      }

      // —— 函数出口：当标签以 ".ret" 结尾时，输出 epilogue
      if (label->label.size() > 4 &&
          label->label.substr(label->label.size() - 4) == ".ret") {
        // 输出 ".ret" 标签
        emit(first);

        // 输出 Label 之后的任何指令（例如 mv a0, ...）
        auto it2 = block->asm_code.begin();
        if (it2 != block->asm_code.end()) ++it2;
        for (; it2 != block->asm_code.end(); ++it2) {
          emit(*it2);
        }

        // epilogue：恢复 ra、恢复 fp、恢复 sp，并 Ret
        int stack_size = current_func->temp_stack_size + current_func->reg_stack_size;
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::Load::create(ASM::Reg::ra, ASM::Reg::sp, 0)));
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::Load::create(ASM::Reg::fp, ASM::Reg::sp, 4)));
        emit(std::static_pointer_cast<ASM::Inst>(
            ASM::ArithImm::create(ASM::Reg::sp, ASM::Reg::sp, stack_size, ASM::ArithImm::Op::Addi)));
        emit(std::static_pointer_cast<ASM::Inst>(ASM::Ret::create()));
        return;
      }
    }
  }

  // 普通 BasicBlock（既不是函数入口，也不是出口），直接输出所有指令
  for (auto &inst : block->asm_code) {
    emit(inst);
  }
}

// void ASMEmitter::emit(const ASM::InstPtr &inst) {
//   // 先用 reg_map 替换虚拟寄存器到真实寄存器
//   inst->replace_all(reg_map);

//   // 如果是 Label，则不缩进；否则缩进四个空格输出
//   if (std::dynamic_pointer_cast<ASM::Label>(inst)) {
//     output << inst->to_string() << std::endl;
//   } else {
//     output << "    " << inst->to_string() << std::endl;
//   }
// }

void ASMEmitter::emit(const ASM::InstPtr &inst) {
  // 先用 reg_map 替换虚拟寄存器到真实寄存器
  inst->replace_all(reg_map);

  // 如果是 “mv x, x” 这种自我赋值，就直接跳过，不输出
  if (auto mv = std::dynamic_pointer_cast<ASM::Mv>(inst)) {
    if (mv->rd == mv->rs) {
      return;
    }
  }

  // 如果是 Label，则不缩进；否则缩进四个空格输出
  if (std::dynamic_pointer_cast<ASM::Label>(inst)) {
    output << inst->to_string() << std::endl;
  } else {
    output << "    " << inst->to_string() << std::endl;
  }
}