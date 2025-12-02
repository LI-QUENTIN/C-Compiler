#include "inst_selector.hpp"

#include <cassert>
#include <memory>

#include "codegen/asm_emitter.hpp"

static const ASM::Reg arg_regs[] = {ASM::Reg::a0, ASM::Reg::a1, ASM::Reg::a2, ASM::Reg::a3, ASM::Reg::a4, ASM::Reg::a5, ASM::Reg::a6, ASM::Reg::a7};

void InstSelector::select(Module &mod) {
  for (auto &func : mod.functions) {
    select(func);
  }
}

// void InstSelector::select(FunctionPtr &func) {
//   current_func = func;
//   arg_index = 0;
//   var_offset.clear();
//   current_func->temp_stack_size = 0;
//   for (auto &block : func->blocks) {
//     block->asm_code = select(block->ir_code);
//   }
// }

void InstSelector::select(FunctionPtr &func) {
  current_func = func;
  arg_index = 0;
  var_offset.clear();
  current_func->temp_stack_size = 0;

  // 1) 扫描第一块 IR，收集所有 DEC 的栈偏移
  for (auto &node : func->blocks.front()->ir_code) {
    if (auto dec = std::dynamic_pointer_cast<IR::Dec>(node)) {
      int offset = current_func->temp_stack_size;
      current_func->temp_stack_size += dec->size;
      var_offset[dec->name] = offset;
    }
  }

  // 2) 在第一块的 asm_code 开头插入一次性 addi 指令，计算各局部数组基址
  {
    ASM::Code prologue;
    for (auto &p : var_offset) {
      // virtual reg p.first 以后由寄存器分配映射到物理 reg
      prologue.push_back(
        ASM::ArithImm::create(
          ASM::Reg(p.first),    // rd = 虚拟寄存器名，例如 "a"
          ASM::Reg::fp,         // rs1 = fp
          -p.second,            // -offset
          ASM::ArithImm::Op::Addi
        )
      );
    }
    // 确保 first_block 已经有 asm_code 容器
    auto &first_block_code = func->blocks.front()->asm_code;
    first_block_code.insert(first_block_code.begin(),
                            prologue.begin(),
                            prologue.end());
  }

  // 然后再正常为每个 BasicBlock 生成指令
  for (auto &block : func->blocks) {
    block->asm_code = select(block->ir_code);
  }
}

ASM::Code InstSelector::select(const IR::Code &ir_code) {
  ASM::Code asm_code;
  for (const auto &node : ir_code) {
    auto code = select(node);
    asm_code.insert(asm_code.end(), code.begin(), code.end());
  }
  ASM::Code code;
  return asm_code;
}

ASM::Code InstSelector::select(const IR::NodePtr &node) {
#define SELECT_NODE(type)                                   \
  if (auto p = std::dynamic_pointer_cast<IR::type>(node)) { \
    return select##type(p);                                 \
  }

  // 对于每种不同类型的 IR 节点，调用相应的 select 函数
  // 如果你添加了新的 IR 节点类型，记得在这里添加对应的 select 函数
  SELECT_NODE(LoadImm)
  SELECT_NODE(Assign)
  SELECT_NODE(Binary)
  SELECT_NODE(Unary)
  SELECT_NODE(Label)
  SELECT_NODE(Goto)
  SELECT_NODE(Function)
  SELECT_NODE(Call)
  SELECT_NODE(Arg)
  SELECT_NODE(Return)
  SELECT_NODE(CondGoto)
  SELECT_NODE(Store)
  SELECT_NODE(Load)
  SELECT_NODE(Dec)
  SELECT_NODE(GlobalVar)
  SELECT_NODE(AddrOf)
  SELECT_NODE(Param)

#warning Add more IR node types if needed

  assert(false && "Unknown IR node type");
}

ASM::Code InstSelector::selectParam(const IR::ParamPtr &node) {
  ASM::Code code;
  // node->x 是 IR 中参数的名字，例如 "a" 或 "b"，reg_map 映射后
  // 假设 reg_map["a"] = t0，那么我们要做： mv t0, a0
  // 把第 arg_index 个参数寄存器（a0, a1, ...）拷贝到 node->x 对应的寄存器
  code.push_back(
      ASM::Mv::create( ASM::Reg(node->x), arg_regs[arg_index] )
  );
  arg_index++;
  return code;
}


ASM::Code InstSelector::selectLoadImm(const IR::LoadImmPtr &node) {
  ASM::Code code;
  code.push_back(ASM::Li::create(ASM::Reg(node->x), node->k));
  return code;
}

ASM::Code InstSelector::selectAssign(const IR::AssignPtr &node) {
  ASM::Code code;
  ASM::Reg dst = ASM::Reg(node->x);
  ASM::Reg src = ASM::Reg(node->y);
  // a = b -> mv reg(a), reg(b)
  if (dst != src) {
    code.push_back(ASM::Mv::create(dst, src));
  }
  return code;
}


// ASM::Code InstSelector::selectBinary(const IR::BinaryPtr &node) {
//   ASM::Code code;
//   ASM::Arith::Op op;

//   switch (node->op) {
//     case BinaryOp::Add:
//       op = ASM::Arith::Op::Add;
//       break;
//     case BinaryOp::Sub:
//       op = ASM::Arith::Op::Sub;
//       break;
//     case BinaryOp::Mul:
//       op = ASM::Arith::Op::Mul;
//       break;
//     case BinaryOp::Div:
//       op = ASM::Arith::Op::Div;
//       break;
//     case BinaryOp::Mod:
//       op = ASM::Arith::Op::Rem;
//       break;
//     default:
//       assert(false && "Unsupported binary operation");
//   }
//   code.push_back(ASM::Arith::create(
//       ASM::Reg(node->x),
//       ASM::Reg(node->y),
//       ASM::Reg(node->z),
//       op
//   ));
//   return code;
// }

ASM::Code InstSelector::selectBinary(const IR::BinaryPtr &node) {
  ASM::Code code;

  // —— 如果其中一个操作数恰好是常量（形如 "#123"），先把它载到寄存器
  auto isImm = [&](const std::string &s)->bool {
    return !s.empty() && (isdigit(s[0]) || (s[0]=='-' && isdigit(s[1])));
  };
  std::string y = node->y, z = node->z;
  ASM::Reg regY(y), regZ(z);

  if (node->op == BinaryOp::Mul && isImm(z)) {
    // 用临时物理寄存器 t0 已经被 IR 常量占用，改用 t1… 假设我们选 t2
    code.push_back(ASM::Li::create(ASM::Reg("imm"), std::stoi(z)));
    regZ = ASM::Reg("imm");  // 下面的 mul 就用这个临时寄存器
  } else if (node->op == BinaryOp::Mul && isImm(y)) {
    code.push_back(ASM::Li::create(ASM::Reg("imm"), std::stoi(y)));
    regY = ASM::Reg("imm");
  }

  ASM::Arith::Op op;
  switch (node->op) {
    case BinaryOp::Add:
      op = ASM::Arith::Op::Add;
      break;
    case BinaryOp::Sub:
      op = ASM::Arith::Op::Sub;
      break;
    case BinaryOp::Mul:
      op = ASM::Arith::Op::Mul;
      break;
    case BinaryOp::Div:
      op = ASM::Arith::Op::Div;
      break;
    case BinaryOp::Mod:
      op = ASM::Arith::Op::Rem;
      break;
    default:
      assert(false && "Unsupported binary operation");
  }
  code.push_back(ASM::Arith::create(
      ASM::Reg(node->x),
      regY,
      regZ,
      op
  ));
  return code;
}



ASM::Code InstSelector::selectUnary(const IR::UnaryPtr &node) {
  ASM::Code code;

  switch (node->op) {
    case BinaryOp::Not:
      // y = (x == 0) ? 1 : 0 => sltiu y, x, 1
      code.push_back(ASM::ArithImm::create(
          ASM::Reg(node->x),
          ASM::Reg(node->y),
          1,
          ASM::ArithImm::Op::Sltiu
      ));
      break;

    case BinaryOp::Sub:
      // y = -x => sub y, zero, x
      code.push_back(ASM::Arith::create(
          ASM::Reg(node->x),
          ASM::Reg::zero,
          ASM::Reg(node->y),
          ASM::Arith::Op::Sub
      ));
      break;

    default:
      ASSERT(false, "Unsupported unary operation");
  }

  return code;
}


ASM::Code InstSelector::selectLabel(const IR::LabelPtr &node) {
  ASM::Code code;
  code.push_back(ASM::Label::create(node->label));
  return code;
}


ASM::Code InstSelector::selectGoto(const IR::GotoPtr &node) {
  ASM::Code code;
  code.push_back(ASM::Jump::create(node->label));
  return code;
}


ASM::Code InstSelector::selectFunction(const IR::FunctionPtr &node) {
  ASM::Code code;
  code.push_back(ASM::Label::create(node->name));
  return code;
}


ASM::Code InstSelector::selectCall(const IR::CallPtr &node) {
  ASM::Code code;
  // CALL func -> call func
  // x = CALL func -> call func; mv reg(x), a0
  code.push_back(ASM::Call::create(node->func));
  if (!node->x.empty()) {
    ASM::Reg dst = ASM::Reg(node->x);
    if (dst != ASM::Reg::a0) {
      code.push_back(ASM::Mv::create(dst, ASM::Reg::a0));
    }
  }
  arg_index = 0;
  return code;
}


ASM::Code InstSelector::selectArg(const IR::ArgPtr &node) {
  ASM::Code code;
  // ARG x -> mv ak, reg(x), k is the index of the argument
  if (arg_index < 8) {
    code.push_back(ASM::Mv::create(arg_regs[arg_index], ASM::Reg(node->x)));
    arg_index++;
  } else {
    // More than 8 arguments: would need to handle stack passing (not implemented)
    assert(false && "Too many arguments for RISC-V calling convention");
  }
  return code;
}


ASM::Code InstSelector::selectReturn(const IR::ReturnPtr &node) {
  ASM::Code code;
  if (!node->x.empty()) {
    code.push_back(ASM::Mv::create(ASM::Reg::a0, ASM::Reg(node->x)));
  }
  return code;
}



// ASM::Code InstSelector::selectCondGoto(const IR::CondGotoPtr &node) {
//   ASM::Code code;
//   // IF lhs op rhs GOTO label -> branch instruction
//   ASM::Branch::Op br_op;
//   switch (node->op) {
//     case BinaryOp::Eq:
//       br_op = ASM::Branch::Op::Beq;
//       break;
//     case BinaryOp::Ne:
//       br_op = ASM::Branch::Op::Bne;
//       break;
//     case BinaryOp::Lt:
//       br_op = ASM::Branch::Op::Blt;
//       break;
//     case BinaryOp::Ge:
//       br_op = ASM::Branch::Op::Bge;
//       break;
//     case BinaryOp::Gt:
//       br_op = ASM::Branch::Op::Bgt;
//       break;
//     case BinaryOp::Le:
//       br_op = ASM::Branch::Op::Ble;
//       break;
//     default:
//       assert(false && "Unsupported conditional operation");
//   }
//   code.push_back(ASM::Branch::create(
//       ASM::Reg(node->lhs),
//       ASM::Reg(node->rhs),
//       node->label,
//       br_op
//   ));
//   return code;
// }

ASM::Code InstSelector::selectCondGoto(const IR::CondGotoPtr &node) {
  ASM::Code code;
  // —— 修改点 2：如果 rhs 恰好是常量 "0"，直接把它映射为 x0（zero）
  if (node->rhs == "0") {
    ASM::Branch::Op br_op;
    switch (node->op) {
      case BinaryOp::Eq: br_op = ASM::Branch::Op::Beq; break;
      case BinaryOp::Ne: br_op = ASM::Branch::Op::Bne; break;
      case BinaryOp::Lt: br_op = ASM::Branch::Op::Blt; break;
      case BinaryOp::Ge: br_op = ASM::Branch::Op::Bge; break;
      case BinaryOp::Gt: br_op = ASM::Branch::Op::Bgt; break;
      case BinaryOp::Le: br_op = ASM::Branch::Op::Ble; break;
      default: assert(false && "Unsupported conditional operation");
    }
    // 直接比较 lhs 和 zero
    code.push_back(ASM::Branch::create(
        ASM::Reg(node->lhs),
        ASM::Reg::zero,
        node->label,
        br_op
    ));
    return code;
  }
  // —— 否则按原逻辑（比较两个寄存器）
  ASM::Branch::Op br_op;
  switch (node->op) {
    case BinaryOp::Eq:  br_op = ASM::Branch::Op::Beq;  break;
    case BinaryOp::Ne:  br_op = ASM::Branch::Op::Bne;  break;
    case BinaryOp::Lt:  br_op = ASM::Branch::Op::Blt;  break;
    case BinaryOp::Ge:  br_op = ASM::Branch::Op::Bge;  break;
    case BinaryOp::Gt:  br_op = ASM::Branch::Op::Bgt;  break;
    case BinaryOp::Le:  br_op = ASM::Branch::Op::Ble; break;
    default: assert(false && "Unsupported conditional operation");
  }
  code.push_back(ASM::Branch::create(
      ASM::Reg(node->lhs),
      ASM::Reg(node->rhs),
      node->label,
      br_op
  ));
  return code;
}

ASM::Code InstSelector::selectStore(const IR::StorePtr &node) {
  ASM::Code code;
  // *addr = value -> sw value, 0(addr)
  code.push_back(ASM::Store::create(
      ASM::Reg(node->addr),
      ASM::Reg(node->value),
      0
  ));
  return code;
}

ASM::Code InstSelector::selectLoad(const IR::LoadPtr &node) {
  ASM::Code code;
  // x = *addr -> lw x, 0(addr)
  code.push_back(ASM::Load::create(
      ASM::Reg(node->x),
      ASM::Reg(node->addr),
      0
  ));
  return code;
}

ASM::Code InstSelector::selectDec(const IR::DecPtr &node) {
  ASM::Code code;
  int offset = current_func->temp_stack_size;
  current_func->temp_stack_size += node->size;
  // 2) 记录这个数组的起始栈偏移
  var_offset[node->name] = offset;
  // 3) 生成指令：把 FP + （-offset） 算作数组基地址，存入虚拟寄存器 node->name
  //    这样后面 IR 里“t3 = a + t2”中，a 就是一个已经含有正确地址的寄存器
  code.push_back(ASM::ArithImm::create(
      ASM::Reg(node->name),    // rd = 数组名对应的虚拟寄存器
      ASM::Reg::fp,            // rs1 = fp
      -offset,                 // imm = -offset
      ASM::ArithImm::Op::Addi  // addi rd, fp, -offset
  ));
  return code;
}

ASM::Code InstSelector::selectGlobalVar(const IR::GlobalVarPtr &node) {
  ASM::Code code;
  // GLOBAL name: #size = #init_value
  // Emitted in data section by asm_emitter, not here
  // 1) 在当前函数上为这个局部数组分配栈空间
  return code;
}

// ASM::Code InstSelector::selectAddrOf(const IR::AddrOfPtr &node) {
//   ASM::Code code;
//   // x = &var -> la x, var
//   code.push_back(ASM::La::create(
//       ASM::Reg(node->x),
//       node->var
//   ));
//   return code;
// }

ASM::Code InstSelector::selectAddrOf(const IR::AddrOfPtr &node) {
  ASM::Code code;
  // &var 对全局和局部区分
  if (var_offset.count(node->var)) {
    int off = var_offset[node->var];
    code.push_back(ASM::ArithImm::create(
        ASM::Reg(node->x),
        ASM::Reg::fp,
        -off,
        ASM::ArithImm::Op::Addi
    ));
  } else {
    code.push_back(ASM::La::create(
        ASM::Reg(node->x),
        node->var
    ));
  }
  return code;
}

