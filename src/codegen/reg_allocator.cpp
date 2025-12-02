#include "reg_allocator.hpp"

#include <set>

void RegAllocator::allocate(Module &mod) {
  for (auto &func : mod.functions) {
    allocate(func);
  }
}

// void RegAllocator::allocate(FunctionPtr &func) {
//   func->alloc_reg(8);   // allocate space for return address and previous fp
//   ASM::RegMap reg_map;  // virtual register to physical register
//   std::set<ASM::Reg> available_regs = {
//       ASM::Reg::t0,  ASM::Reg::t1, ASM::Reg::t2, ASM::Reg::t3, ASM::Reg::t4,
//       ASM::Reg::t5,  ASM::Reg::t6, ASM::Reg::s2, ASM::Reg::s3, ASM::Reg::s4,
//       ASM::Reg::s5,  ASM::Reg::s6, ASM::Reg::s7, ASM::Reg::s8, ASM::Reg::s9,
//       ASM::Reg::s10, ASM::Reg::s11};
//   // 在这里实现寄存器分配算法，将结果保存在 reg_map 中
//   // tips: 对于朴素的仅用到三个寄存器的算法，可能用不到 reg_map

// #warning Not implemented: RegAllocator::allocate

//   func->reg_map = reg_map;
// }

void RegAllocator::allocate(FunctionPtr &func) {
  func->alloc_reg(8);  // 为返回地址和旧的 fp 分配栈空间

  ASM::RegMap reg_map;

  // 简单的寄存器池
  std::vector<ASM::Reg> phys_regs = {
    ASM::Reg::t0, ASM::Reg::t1, ASM::Reg::t2, 
    ASM::Reg::t3, ASM::Reg::t4, ASM::Reg::t5, 
    ASM::Reg::t6, ASM::Reg::s2, ASM::Reg::s3,
    ASM::Reg::s4, ASM::Reg::s5, ASM::Reg::s6,
    ASM::Reg::s7, ASM::Reg::s8, ASM::Reg::s9,
    ASM::Reg::s10, ASM::Reg::s11
  };
  int phys_idx = 0;

  // 遍历所有基本块
  for (auto &bb : func->blocks) {
    for (auto &inst : bb->asm_code) {
      // 获取使用的虚拟寄存器
      auto uses = inst->get_uses();
      auto defs = inst->get_defs();

      for (const auto &reg : uses) {
        if (!reg.is_phys() && reg_map.find(reg) == reg_map.end()) {
          reg_map.insert({reg, phys_regs[phys_idx++ % phys_regs.size()]});
        }
      }
      for (const auto &reg : defs) {
        if (!reg.is_phys() && reg_map.find(reg) == reg_map.end()) {
          reg_map.insert({reg, phys_regs[phys_idx++ % phys_regs.size()]});
        }
      }
      // 替换当前指令中的虚拟寄存器
      inst->replace_all(reg_map);
    }
  }

  func->reg_map = reg_map;
}


// #include "reg_allocator.hpp"
// #include <set>

// void RegAllocator::allocate(Module &mod) {
//   for (auto &func : mod.functions) {
//     allocate(func);
//   }
// }

// void RegAllocator::allocate(FunctionPtr &func) {
//   func->alloc_reg(8);  // 为返回地址和旧 fp 分配栈空间

//   ASM::RegMap reg_map;

//   // 可用物理寄存器池
//   std::vector<ASM::Reg> phys_regs = {
//       ASM::Reg::t0, ASM::Reg::t1, ASM::Reg::t2, ASM::Reg::t3, ASM::Reg::t4,
//       ASM::Reg::t5, ASM::Reg::t6,
//       ASM::Reg::s2, ASM::Reg::s3, ASM::Reg::s4, ASM::Reg::s5, ASM::Reg::s6,
//       ASM::Reg::s7, ASM::Reg::s8, ASM::Reg::s9, ASM::Reg::s10, ASM::Reg::s11
//   };

//   int phys_idx = 0;
//   std::set<ASM::Reg> used_phys;

//   // 遍历所有基本块和指令
//   for (auto &bb : func->blocks) {
//     for (auto &inst : bb->asm_code) {
//       auto uses = inst->get_uses();
//       auto defs = inst->get_defs();

//       // 为使用的虚拟寄存器分配物理寄存器
//       for (const auto &reg : uses) {
//         if (!reg.is_phys() && reg_map.find(reg) == reg_map.end()) {
//           // 找一个未被用过的物理寄存器
//           while (phys_idx < phys_regs.size() && used_phys.count(phys_regs[phys_idx])) {
//             phys_idx++;
//           }
//           if (phys_idx >= phys_regs.size()) {
//             throw std::runtime_error("寄存器不足，建议实现更高级的寄存器分配器");
//           }
//           reg_map.insert({reg, phys_regs[phys_idx]});
//           used_phys.insert(phys_regs[phys_idx]);
//         }
//       }

//       // 为定义的虚拟寄存器分配物理寄存器
//       for (const auto &reg : defs) {
//         if (!reg.is_phys() && reg_map.find(reg) == reg_map.end()) {
//           while (phys_idx < phys_regs.size() && used_phys.count(phys_regs[phys_idx])) {
//             phys_idx++;
//           }
//           if (phys_idx >= phys_regs.size()) {
//             throw std::runtime_error("寄存器不足，建议实现更高级的寄存器分配器");
//           }
//           reg_map.insert({reg, phys_regs[phys_idx]});
//           used_phys.insert(phys_regs[phys_idx]);
//         }
//       }

//       // 替换虚拟寄存器为物理寄存器
//       inst->replace_all(reg_map);
//     }
//   }

//   func->reg_map = reg_map;
// }
