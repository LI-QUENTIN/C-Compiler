#include "cfg_builder.hpp"
#include <unordered_map>

Module CFGBuilder::build(IR::Code code) {
  Module mod;
  IR::Code current;
  for (auto &inst : code) {
    if (auto gv = std::dynamic_pointer_cast<IR::GlobalVar>(inst)) {
      mod.global_vars.push_back(gv);
      continue;
    }

    if (auto f = std::dynamic_pointer_cast<IR::Function>(inst)) {
      if (!current.empty()) {
        mod.functions.push_back(build_single_func(current));
        current.clear();
      }
    }
    current.push_back(inst);
  }
  if (!current.empty()) {
    mod.functions.push_back(build_single_func(current));
  }
  return mod;
}


FunctionPtr CFGBuilder::build_single_func(IR::Code code) {
  std::vector<BasicBlockPtr> blocks;
  std::unordered_map<std::string, BasicBlockPtr> label_map;
  std::string func_name;
  bool void_ret = false;

  // 提取函数名
  if (!code.empty() && std::dynamic_pointer_cast<IR::Function>(code.front())) {
    func_name = std::dynamic_pointer_cast<IR::Function>(code.front())->name;
  }

  // 跳过 FUNCTION 节点
  auto it = code.begin();
  if (it != code.end() && std::dynamic_pointer_cast<IR::Function>(*it)) {
    ++it;
  }


  // 入口基本块：使用首个 LABEL，否则创建 entry
  BasicBlockPtr entry;
  if (it != code.end() && std::dynamic_pointer_cast<IR::Label>(*it)) {
    auto lbl = std::dynamic_pointer_cast<IR::Label>(*it);
    entry = BasicBlock::create(lbl->label);
    entry->ir_code.push_back(*it);
    ++it;
  } else {
    entry = BasicBlock::create(func_name + ".entry");
//    entry->ir_code.push_back(IR::Label::create(func_name + ".entry"));
  }
  blocks.push_back(entry);
  entry->ir_code.insert(entry->ir_code.begin(), std::dynamic_pointer_cast<IR::Function>(code.front()));
  label_map[entry->label] = entry;
  auto cur = entry;

  // 划分其余基本块
  for (; it != code.end(); ++it) {
    auto &inst = *it;
    if (std::dynamic_pointer_cast<IR::Function>(inst)) continue;
    if (auto L = std::dynamic_pointer_cast<IR::Label>(inst)) {
      auto bb = BasicBlock::create(L->label);
      blocks.push_back(bb);
      label_map[L->label] = bb;
      cur->successors.push_back(bb);
      bb->predecessors.push_back(cur);
      cur = bb;
      cur->ir_code.push_back(inst);
    } else if (auto G = std::dynamic_pointer_cast<IR::Goto>(inst)) {
      cur->ir_code.push_back(inst);
    } else if (auto R = std::dynamic_pointer_cast<IR::Return>(inst)) {
      if (R->x.empty()) {
        cur->ir_code.push_back(IR::Goto::create(func_name + ".ret"));
        void_ret = true;
      } else {
        cur->ir_code.push_back(IR::Assign::create("a0", R->x));
        cur->ir_code.push_back(IR::Goto::create(func_name + ".ret"));
      }
    } else {
      cur->ir_code.push_back(inst);
    }
  }

  // 退出基本块
  auto exit_bb = BasicBlock::create(func_name + ".ret");
  exit_bb->ir_code.push_back(IR::Label::create(func_name + ".ret"));
  if (!void_ret) {
    exit_bb->ir_code.push_back(IR::Return::create("a0"));
  } else {
    exit_bb->ir_code.push_back(IR::Return::create());
  }
  blocks.push_back(exit_bb);
  label_map[exit_bb->label] = exit_bb;

  // 连接所有 GOTO 后继
  for (auto &bb : blocks) {
    for (auto &node : bb->ir_code) {
      if (auto G = std::dynamic_pointer_cast<IR::Goto>(node)) {
        auto found = label_map.find(G->label);
        if (found != label_map.end()) {
          bb->successors.push_back(found->second);
          found->second->predecessors.push_back(bb);
        }
      }
    }
  }

  return Function::create(func_name, blocks);
}

std::string CFGBuilder::new_label() {
  static int cnt = 0;
  return "L" + std::to_string(cnt++);
}