#include "ir_translator.hpp"
#include <cassert>
#include <optional>

std::string IRTranslator::new_temp() {
  return "t" + std::to_string(cnt++);
}

IR::Code IRTranslator::translate(AST::NodePtr n) {
  if (auto x = std::dynamic_pointer_cast<AST::CompUnit>(n)) return translateCompUnit(x);
  if (auto x = std::dynamic_pointer_cast<AST::FuncDef>(n)) return translateFuncDef(x);
  if (auto x = std::dynamic_pointer_cast<AST::Block>(n)) return translateBlock(x);
  if (auto x = std::dynamic_pointer_cast<AST::VarDecl>(n)) return translateVarDecl(x);
  if (auto x = std::dynamic_pointer_cast<AST::VarDef>(n)) return translateVarDef(x);
  if (auto x = std::dynamic_pointer_cast<AST::AssignStmt>(n)) return translateAssignStmt(x);
  if (auto x = std::dynamic_pointer_cast<AST::ReturnStmt>(n)) return translateReturnStmt(x);
  if (auto x = std::dynamic_pointer_cast<AST::EmptyStmt>(n)) return translateEmptyStmt(x);
  if (auto x = std::dynamic_pointer_cast<AST::IfStmt>(n)) return translateIfStmt(x);
  if (auto x = std::dynamic_pointer_cast<AST::WhileStmt>(n)) return translateWhileStmt(x);
  if (auto x = std::dynamic_pointer_cast<AST::FuncCall>(n)) return translateFuncCall(x, "");
  if (auto x = std::dynamic_pointer_cast<AST::BinaryExp>(n)) return translateBinaryExp(x, new_temp());
  // if (auto x = std::dynamic_pointer_cast<AST::UnaryExp>(n)) return translateUnaryExp(x, new_temp());
  if (auto x = std::dynamic_pointer_cast<AST::ArrayInit>(n)) return translateArrayInit(x, "");

  // 如果有未处理的 AST 节点，触发断言
  assert(false && "Unhandled AST node in translate");
  return {};

}

// 辅助函数，除去 type_checker 给变量的 unigue_name 加的下标
static std::string demangle(const std::string &s) {
  auto pos = s.rfind('_');
  if (pos != std::string::npos && pos + 1 < s.size() && isdigit(s[pos + 1])) {
      return s.substr(0, pos);
  }
  return s;
}

IR::Code IRTranslator::translateExp(AST::NodePtr n, const std::string &p) {
  if (auto x = std::dynamic_pointer_cast<AST::BinaryExp>(n)) return translateBinaryExp(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::UnaryExp>(n)) return translateUnaryExp(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::FuncCall>(n)) return translateFuncCall(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::IntConst>(n)) return translateIntConst(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::LVal>(n)) return translateLVal(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::ArrayInit>(n)) return translateArrayInit(x, p);
  if (auto x = std::dynamic_pointer_cast<AST::Dim>(n)) return translateDim(x, p);
  assert(false && "Unhandled AST node in translateExp");
  return {};
}

IR::Code IRTranslator::translateCompUnit(AST::CompUnitPtr node) {
  IR::Code ir;
  for (auto &u : node->units) {
      if (auto var_decl = std::dynamic_pointer_cast<AST::VarDecl>(u)) {
          auto c = translateGlobalVarDecl(var_decl);
          ir.insert(ir.end(), c.begin(), c.end());
      } else if (auto func_def = std::dynamic_pointer_cast<AST::FuncDef>(u)) {
          auto c = translate(func_def);
          ir.insert(ir.end(), c.begin(), c.end());
      } else {
          assert(false && "Unsupported node in CompUnit");
      }
  }
  return ir;
}

IR::Code IRTranslator::translateGlobalVarDecl(AST::VarDeclPtr node) {
  IR::Code ir;
  for (auto &def : node->defs) {
      auto c = IRTranslator::translateGlobalVarDef(def);
      ir.insert(ir.end(), c.begin(), c.end());
  }
  return ir;
}

IR::Code IRTranslator::translateGlobalVarDef(AST::VarDefPtr node) {
  IR::Code ir;
  std::string var_name = demangle(node->ident);
  bool is_array = false;
  int size = 4; // 默认标量大小
  int init = 0; // 默认初始化值
  if(auto init_value = std::dynamic_pointer_cast<AST::IntConst>(node->def[0]))
    init = init_value->value; // 默认初始化值

  // 处理维度和初始化
  for (auto &def_node : node->def) {
      if (auto dim = std::dynamic_pointer_cast<AST::Dim>(def_node)) {
          is_array = true;
          size = 1;
          for (auto &dim_expr : dim->dims) {
              if (auto ic = std::dynamic_pointer_cast<AST::IntConst>(dim_expr)) {
                  size *= ic->value;
              } else {
                  assert(false && "Non-constant dimension in global array");
              }
          }
          size *= 4; // 每个元素4字节
      }else if (auto init_value = std::dynamic_pointer_cast<AST::ArrayInit>(def_node)) {
          auto temp = new_temp();
          auto init = translateArrayInit(init_value,temp); // 初始化值
          ir.insert(ir.begin(), init.begin(), init.end());

      }
  }

  // 记录全局变量名
  IRTranslator::global_vars.insert(var_name);

  // 生成GLOBAL指令
  if (is_array) {
      //ir.push_back(IR::GlobalVar::create(var_name, size));
  } else {
      ir.push_back(IR::GlobalVar::create(var_name, size, init));
  }

  return ir;
}


IR::Code IRTranslator::translateFuncDef(AST::FuncDefPtr node) {
  IR::Code ir;
  // 函数标记
  ir.push_back(IR::Function::create(node->name));
  // 参数声明
  for (auto &param : node->params) {
    ir.push_back(IR::Param::create(demangle(param->ident)));
    // if(param->btype == BasicType::Pointer) {
    //   ir.push_back(IR::Dec::create(demangle(param->ident), 4));
      
    // }
  }
  // 函数体
  auto body_ir = translate(node->block);
  ir.insert(ir.end(), body_ir.begin(), body_ir.end());
  // 若函数末尾没有Return，则添加默认Return
  // 可加可不加
  if (body_ir.empty() || !std::dynamic_pointer_cast<IR::Return>(*(--ir.end()))) {
    ir.push_back(IR::Return::create());
  }
  return ir;
}

IR::Code IRTranslator::translateBlock(AST::BlockPtr node) {
  IR::Code ir;
  current_offset = 0; // 重置当前偏移量
  scope_manager.enter_scope();
  
  // 保存当前作用域的变量
  std::unordered_map<std::string, std::string> saved_vars;
  
  // 处理变量声明（需要先处理以确定哪些变量需要保存）
  for (auto& s : node->stmts) {
    if (auto var_decl = std::dynamic_pointer_cast<AST::VarDecl>(s)) {
      for (const auto& def : var_decl->defs) {
        std::string var_name = demangle(def->ident);  // 获取变量名
        if (scope_manager.is_local(var_name)) {
            // 保存旧值
            std::string tmp = new_temp();  // 为每个变量生成临时变量
            ir.push_back(IR::Assign::create(tmp, var_name));  // 将变量的值赋给临时变量
            saved_vars[var_name] = tmp;  // 将变量和临时变量的映射保存到 saved_vars
        }
      }
    }
  }

  for (auto &s : node->stmts) {
    auto c = translate(s);
    ir.insert(ir.end(), c.begin(), c.end());
  }

    // 恢复被覆盖的变量
  for (auto& [var, tmp] : saved_vars) {
    ir.push_back(IR::Assign::create(var, tmp));
  }

  scope_manager.exit_scope();
  
  
  return ir;
}


IR::Code IRTranslator::translateFuncCall(AST::FuncCallPtr node, const std::string &p) {
  IR::Code ir;

  // 处理参数列表
  std::vector<std::string> args_temp;
  for (size_t i = 0; i < node->args.size(); ++i) {
    std::string arg_temp = new_temp();
    
    // 递归处理参数：如果参数本身是函数调用，先翻译参数
    if (auto nested_func_call = std::dynamic_pointer_cast<AST::FuncCall>(node->args[i])) {
      // 先处理嵌套的函数调用
      // 由于该函数是个参数，所以必然不是 void 类型
      auto nested_ir = translateFuncCall(nested_func_call, arg_temp);
      ir.insert(ir.end(), nested_ir.begin(), nested_ir.end());
    } else {
      auto c = translateExp(node->args[i], arg_temp);  // 翻译每个参数表达式
      ir.insert(ir.end(), c.begin(), c.end());
    }
    
    // 确保将每个参数都通过 ARG 传递给函数
    args_temp.push_back(arg_temp);
  }

  for (size_t i = 0; i < args_temp.size(); i++)
  {
    ir.push_back(IR::Arg::create(args_temp[i]));// 传递参数
  }
  

  // 调用函数并生成 IR，使用传递的参数
  if (!p.empty()) {
    ir.push_back(IR::Call::create(p, node->name));  // 如果有返回值变量，传递它
  } else {
    ir.push_back(IR::Call::create(node->name));  // 仅传递函数名
  }

  return ir;
}





IR::Code IRTranslator::translateReturnStmt(AST::ReturnStmtPtr node) {
  IR::Code ir;
  if (node->exp) {
    std::string tmp = new_temp();
    auto c = translateExp(node->exp, tmp);
    ir.insert(ir.end(), c.begin(), c.end());
    ir.push_back(IR::Return::create(tmp));
  } else {
    ir.push_back(IR::Return::create());
  }
  return ir;
}


IR::Code IRTranslator::translateVarDecl(AST::VarDeclPtr node) {
  IR::Code ir;
  for (auto &d : node->defs) {
    auto c = translateVarDef(d);
    ir.insert(ir.end(), c.begin(), c.end());
  }
  return ir;
}


static int label_cnt = 0;

IR::Code IRTranslator::translateBinaryExp(AST::BinaryExpPtr node, const std::string &p) {
  IR::Code ir;
  using Op = BinaryOp;
  Op op = node->op;

  // 先算左边
  std::string l = new_temp();
  auto c1 = translateExp(node->left, l);
  ir.insert(ir.end(), c1.begin(), c1.end());

  if (!p.empty()) {
    // 1) 逻辑与 &&
    if (op == Op::And) {
      std::string label_false = "L" + std::to_string(label_cnt++);
      std::string label_end   = "L" + std::to_string(label_cnt++);
      // 如果左为 0，短路到 false
      std::string zero1 = new_temp();
      ir.push_back(IR::LoadImm::create(zero1, 0));
      ir.push_back(IR::CondGoto::create(label_false, l, Op::Eq, zero1));
      // 再算右
      std::string r = new_temp();
      auto c2 = translateExp(node->right, r);
      ir.insert(ir.end(), c2.begin(), c2.end());
      ir.push_back(IR::CondGoto::create(label_false, r, Op::Eq, zero1));
      // 都不为 0 则真
      ir.push_back(IR::LoadImm::create(p, 1));
      ir.push_back(IR::Goto::create(label_end));
      // false 分支
      ir.push_back(IR::Label::create(label_false));
      ir.push_back(IR::LoadImm::create(p, 0));
      ir.push_back(IR::Label::create(label_end));
    }
    // 2) 逻辑或 ||
    else if (op == Op::Or) {
      std::string label_true = "L" + std::to_string(label_cnt++);
      std::string label_end  = "L" + std::to_string(label_cnt++);
      // 如果左不为 0，短路到 true
      std::string zero2 = new_temp();
      ir.push_back(IR::LoadImm::create(zero2, 0));
      ir.push_back(IR::CondGoto::create(label_true, l, Op::Ne, zero2));
      // 再算右
      std::string r = new_temp();
      auto c2 = translateExp(node->right, r);
      ir.insert(ir.end(), c2.begin(), c2.end());
      ir.push_back(IR::CondGoto::create(label_true, r, Op::Ne, zero2));
      // 都是 0 则假
      ir.push_back(IR::LoadImm::create(p, 0));
      ir.push_back(IR::Goto::create(label_end));
      // true 分支
      ir.push_back(IR::Label::create(label_true));
      ir.push_back(IR::LoadImm::create(p, 1));
      ir.push_back(IR::Label::create(label_end));
    }
    // 3) 所有比较运算 < > <= >= == !=
    else if (op == Op::Lt || op == Op::Gt || op == Op::Le ||
             op == Op::Ge || op == Op::Eq || op == Op::Ne) {
      // 先算右
      std::string r = new_temp();
      auto c2 = translateExp(node->right, r);
      ir.insert(ir.end(), c2.begin(), c2.end());

      std::string label_true = "L" + std::to_string(label_cnt++);
      std::string label_end  = "L" + std::to_string(label_cnt++);
      // 默认 false
      ir.push_back(IR::LoadImm::create(p, 0));
      // 符合条件跳到 true
      ir.push_back(IR::CondGoto::create(label_true, l, op, r));
      // 跳过赋 1
      ir.push_back(IR::Goto::create(label_end));
      // true: p=1
      ir.push_back(IR::Label::create(label_true));
      ir.push_back(IR::LoadImm::create(p, 1));
      ir.push_back(IR::Label::create(label_end));
    }
    // 4) 其它二元运算（+ - * / % & | ^ << >>）
    else {
      std::string r = new_temp();
      auto c2 = translateExp(node->right, r);
      ir.insert(ir.end(), c2.begin(), c2.end());
      ir.push_back(IR::Binary::create(p, l, r, op));
    }
  }

  return ir;
}


IR::Code IRTranslator::translateUnaryExp(AST::UnaryExpPtr node,
  const std::string &p) {
  IR::Code ir;
  // 先把子表达式算到 t
  std::string t = new_temp();
  auto c = translateExp(node->exp, t);
  ir.insert(ir.end(), c.begin(), c.end());

  if (!p.empty()) {
    if (node->op == BinaryOp::Not) {
      // ----------- 逻辑非的控制流实现 -----------
      // 生成两个唯一标签
      static int not_cnt = 0;
      std::string L_true  = "not" + std::to_string(not_cnt++) + ".true";
      std::string L_end   = "not" + std::to_string(not_cnt++) + ".end";
      // IF t != 0 GOTO L_end      // 如果原值非零，就跳过赋1
      std::string zero = new_temp();
      ir.push_back(IR::LoadImm::create(zero, 0));
      ir.push_back(IR::CondGoto::create(L_end, t, BinaryOp::Ne, zero));
      // 否则 place = #1
      ir.push_back(IR::LoadImm::create(p, 1));
      // 跳到结束
      ir.push_back(IR::Goto::create(L_true));
      // 然后 place = #0
      ir.push_back(IR::Label::create(L_end));
      ir.push_back(IR::LoadImm::create(p, 0));
      // 结束标签
      ir.push_back(IR::Label::create(L_true));
    } else {
      // 其它一元操作（–、& 等）保持原样
      ir.push_back(IR::Unary::create(p, t, node->op));
    }
  }
  return ir;
}



IR::Code IRTranslator::translateIfStmt(AST::IfStmtPtr node) {
  IR::Code ir;

  // 1) 生成 then、else、merge 三个标签
  // static int label_cnt = 0;
  std::string thenL = "L" + std::to_string(label_cnt++);
  std::string elseL = "L" + std::to_string(label_cnt++);
  std::string endL  = "L" + std::to_string(label_cnt++);

  // 2) 如果条件是一个关系运算 exp1 relop exp2，直接生成 “IF exp1 relop exp2 GOTO thenL”
  auto bin = std::dynamic_pointer_cast<AST::BinaryExp>(node->cond);
  if (bin
      && (bin->op == BinaryOp::Eq || bin->op == BinaryOp::Ne
        || bin->op == BinaryOp::Lt || bin->op == BinaryOp::Gt
        || bin->op == BinaryOp::Le || bin->op == BinaryOp::Ge)) {
    // 2a) 计算左右子表达式
    std::string L = new_temp();
    std::string R = new_temp();
    auto c1 = translateExp(bin->left,  L);
    auto c2 = translateExp(bin->right, R);
    ir.insert(ir.end(), c1.begin(), c1.end());
    ir.insert(ir.end(), c2.begin(), c2.end());
    // 2b) 关系跳转
    ir.push_back(IR::CondGoto::create(thenL, L, bin->op, R));
  }
  else {
    // 3) 否则当作 if (cond != 0) 处理
    // std::string cond = new_temp();
    // auto c = translateExp(node->cond, cond);
    // ir.insert(ir.end(), c.begin(), c.end());
    // ir.push_back(IR::CondGoto::create(thenL, cond));
    std::string cond = new_temp();
    auto c = translateExp(node->cond, cond);
    ir.insert(ir.end(), c.begin(), c.end());

    std::string zero = new_temp();
    ir.push_back(IR::LoadImm::create(zero, 0));
    ir.push_back(IR::CondGoto::create(thenL, cond, BinaryOp::Ne, zero)); // IF cond != zero GOTO thenL
  }

  // 4) 条件不满足，跳到 elseL
  ir.push_back(IR::Goto::create(elseL));

  // 5) then 分支
  ir.push_back(IR::Label::create(thenL));
  {
    auto t = translate(node->then_stmt);
    ir.insert(ir.end(), t.begin(), t.end());
  }
  ir.push_back(IR::Goto::create(endL));

  // 6) else 分支
  ir.push_back(IR::Label::create(elseL));
  if (node->else_stmt) {
    auto e = translate(node->else_stmt);
    ir.insert(ir.end(), e.begin(), e.end());
  }
  ir.push_back(IR::Goto::create(endL));

  // 7) merge 标签
  ir.push_back(IR::Label::create(endL));
  return ir;
}

IR::Code IRTranslator::translateWhileStmt(AST::WhileStmtPtr node) {
  IR::Code ir;
  //static int label_cnt = 0;
  std::string start = "L" + std::to_string(label_cnt++);
  std::string bodyL = "L" + std::to_string(label_cnt++);
  std::string end = "L" + std::to_string(label_cnt++);

  // start 标签
  ir.push_back(IR::Label::create(start));

  // 条件判断
  auto bin = std::dynamic_pointer_cast<AST::BinaryExp>(node->cond);
  if (bin && (bin->op == BinaryOp::Eq || bin->op == BinaryOp::Ne
      || bin->op == BinaryOp::Lt || bin->op == BinaryOp::Gt
      || bin->op == BinaryOp::Le || bin->op == BinaryOp::Ge)) {
      // 关系表达式直接用 CondGoto
      std::string L = new_temp(), R = new_temp();
      auto c1 = translateExp(bin->left, L);
      auto c2 = translateExp(bin->right, R);
      ir.insert(ir.end(), c1.begin(), c1.end());
      ir.insert(ir.end(), c2.begin(), c2.end());
      ir.push_back(IR::CondGoto::create(bodyL, L, bin->op, R));
  } else {
      // 其他表达式统一为非零判断
      std::string cond = new_temp();
      auto c = translateExp(node->cond, cond);
      ir.insert(ir.end(), c.begin(), c.end());
      std::string zero = new_temp();
      ir.push_back(IR::LoadImm::create(zero, 0));
      ir.push_back(IR::CondGoto::create(bodyL, cond, BinaryOp::Ne, zero));
  }
  // 条件不满足，跳转到 end
  ir.push_back(IR::Goto::create(end));

  // bodyL 标签
  ir.push_back(IR::Label::create(bodyL));
  // 循环体语句
  auto b = translate(node->body);
  ir.insert(ir.end(), b.begin(), b.end());
  // 回到 start
  ir.push_back(IR::Goto::create(start));

  // end 标签
  ir.push_back(IR::Label::create(end));
  return ir;
}







IR::Code IRTranslator::translateIntConst(AST::IntConstPtr node, const std::string &p) {
  IR::Code ir;
  if (!p.empty()) ir.push_back(IR::LoadImm::create(p, node->value));
  return ir;
}

IR::Code IRTranslator::translateEmptyStmt(AST::EmptyStmtPtr) { return {}; }




IR::Code IRTranslator::translateArrayInit(AST::ArrayInitPtr node, const std::string &p) {
  IR::Code ir;

  for(size_t i = 0; i < size_t(current_dim); i++){
    if(i < node->inits.size()){
//    for (size_t i = 0; i < node->inits.size(); ++i) {
      std::string val = new_temp();
      auto c = translateExp(node->inits[i], val);
      ir.insert(ir.end(), c.begin(), c.end());
      //if(auto con = std::dynamic_pointer_cast<AST::IntConst>(node->inits[i])){
        // 直接计算偏移地址
        std::string addr = new_temp();                  
        ir.push_back(IR::Binary::create(
            addr, 
            p, 
            "#" + std::to_string(current_offset+i*4),
            BinaryOp::Add
        ));
        ir.push_back(IR::Store::create(addr, val));
      // }else{

      // }
    }else{
      // 处理未初始化的元素
      std::string zero = new_temp();
      ir.push_back(IR::LoadImm::create(zero, 0));
      std::string addr = new_temp();                  
      ir.push_back(IR::Binary::create(
          addr, 
          p, 
          "#" + std::to_string(current_offset+i*4),
          BinaryOp::Add
      ));
      ir.push_back(IR::Store::create(addr, zero));
    }
  } 
  int total_size = current_dim * 4;  // Each element is 4 bytes
  current_offset += total_size;  // Update the current offset
  return ir;
}


IR::Code IRTranslator::translateDim(AST::DimPtr node, const std::string &p) {
  IR::Code ir;

  int total_size = 1;
  for (auto &dim_expr : node->dims) {
    if (auto int_const = std::dynamic_pointer_cast<AST::IntConst>(dim_expr)) {
      total_size *= int_const->value;
    }
  }

  ir.push_back(IR::LoadImm::create(p, total_size));
  return ir;
}



// 修改1：优化translateVarDef处理数组初始化的逻辑
IR::Code IRTranslator::translateVarDef(AST::VarDefPtr node) {
  IR::Code ir;
  bool is_array = false;
  int array_size = 1;
  std::string var_name = node->ident;
  var_name = demangle(node->ident);
  scope_manager.add_var(var_name);  // 标记为当前作用域变量
  std::vector<int> dim_sizes;
  current_offset = 0; // 重置当前偏移量

  // 处理维度声明
  for (auto& def_node : node->def) {
    if (auto dim = std::dynamic_pointer_cast<AST::Dim>(def_node)) {
        is_array = true;
        for (auto& dim_expr : dim->dims) {
            if (auto ic = std::dynamic_pointer_cast<AST::IntConst>(dim_expr)) {
              current_dim = ic->value; // 记录最后一个维度的大小 
              dim_sizes.push_back(ic->value); // 记录维度大小 
              array_size *= ic->value;
            } else {
                assert(false && "Non-constant dimension");
            }
        }
    }
    // 数组声明
    if (is_array) {
        array_dims[var_name] = dim_sizes;
        int total_bytes = array_size * 4;
        ir.push_back(IR::Dec::create(var_name, total_bytes));
        // 处理数组初始化
        if (auto init = std::dynamic_pointer_cast<AST::ArrayInit>(def_node)) {
            for (size_t i = 0; i < init->inits.size(); ++i) {
                if(auto con = std::dynamic_pointer_cast<AST::IntConst>(init->inits[i])){
                  std::string val = new_temp();
                  auto c = translateExp(init->inits[i], val);
                  ir.insert(ir.end(), c.begin(), c.end());
                  // 直接计算偏移地址
                  std::string addr = new_temp();                  
                  ir.push_back(IR::Binary::create(
                      addr, 
                      var_name, 
                      "#" + std::to_string(current_offset),
                      BinaryOp::Add
                  ));
                  ir.push_back(IR::Store::create(addr, val));
                  current_offset += 4;
                }else{
                  // 嵌套初始化
                  auto c = translateExp(init->inits[i],var_name);
                  ir.insert(ir.end(), c.begin(), c.end());
                }
            }
        }
    } else if (!node->def.empty()) { // 普通变量初始化
      auto init = node->def.front();
      std::string tmp = new_temp();
      auto c = translateExp(init, tmp);
      ir.insert(ir.end(), c.begin(), c.end());
      ir.push_back(IR::Assign::create(var_name, tmp));
    }
  }
  return ir;
}


//修复关键点：确保数组索引处理时正确读取变量值
IR::Code IRTranslator::translateLVal(AST::LValPtr node, const std::string &p) {
  IR::Code ir;
  std::string var_name = node->ident;
  
    // 检查是否是全局变量
    if (global_vars.count(var_name)) {
      if (node->vals.empty()) { // 标量
          std::string addr = new_temp();
          ir.push_back(IR::AddrOf::create(addr, var_name));
          if (!p.empty()) {
              ir.push_back(IR::Load::create(p, addr));
          }
      } else { // 数组元素
          std::string base_addr = new_temp();
          ir.push_back(IR::AddrOf::create(base_addr, var_name));

          std::string index = new_temp();
          auto index_ir = translateExp(node->vals[0], index);
          ir.insert(ir.end(), index_ir.begin(), index_ir.end());

          std::string offset = new_temp();
          ir.push_back(IR::Binary::create(offset, index, "#4", BinaryOp::Mul));

          std::string addr = new_temp();
          ir.push_back(IR::Binary::create(addr, base_addr, offset, BinaryOp::Add));

          if (!p.empty()) {
              ir.push_back(IR::Load::create(p, addr));
          }
      }
  }else if (node->vals.empty()) { // 标量变量访问
      if (!p.empty()) {
          // 生成明确的变量加载指令
          ir.push_back(IR::Assign::create(p, var_name)); // tX = i
      }
  } else if ( auto c = std::dynamic_pointer_cast<AST::Dim>(node->vals[0])){ // 数组元素访问
      // 处理索引表达式
      // 一维数组
      if(c->dims.size() == 1) {
        std::string index_reg = new_temp();
        auto index_exp = std::dynamic_pointer_cast<AST::Dim>(node->vals[0]);
        auto flag = std::dynamic_pointer_cast<AST::LVal>(index_exp->dims[0]);
        if(flag){
          auto index_ir = translateExp(index_exp->dims[0], index_reg);
          ir.insert(ir.end(), index_ir.begin(), index_ir.end());
        }else{
          auto index_ir = translateExp(node->vals[0], index_reg);
          ir.insert(ir.end(), index_ir.begin(), index_ir.end());
        }

        // 计算偏移量
        std::string offset_reg = new_temp();
        ir.push_back(IR::Binary::create(
            offset_reg, 
            index_reg, 
            "#4",
            BinaryOp::Mul
        ));

        // 计算内存地址
        std::string addr_reg = new_temp();
        ir.push_back(IR::Binary::create(
            addr_reg, 
            var_name, 
            offset_reg,
            BinaryOp::Add
        ));

        // 加载数组元素值
        if (!p.empty()) {
            ir.push_back(IR::Load::create(p, addr_reg)); // tY = *addr_reg
        }
      } else {
        // 获取数组维度信息
        std::vector<int> dim_sizes;
        if (array_dims.find(var_name) != array_dims.end()) {
            dim_sizes = array_dims[var_name];
        }
        //std::reverse(dim_sizes.begin(), dim_sizes.end());
        std::vector<int> reversed_dim_sizes(dim_sizes.rbegin(), dim_sizes.rend());

        std::vector<int> dim_offset;
        for (int i = 0; i < reversed_dim_sizes.size(); ++i) {
          int result = 1;
          for(int j = 0; j < i; ++j) {
            result *= reversed_dim_sizes[j];
          }
          dim_offset.push_back(result);
        }

        //std::vector<int> reversed_c_dims(c->dims.rbegin(), c->dims.rend());
        std::reverse(c->dims.begin(), c->dims.end());
        std::string addr_reg = new_temp();
        ir.push_back(IR::Assign::create(addr_reg, var_name)); // addr_reg = var_name
        for(int i = 0; i < c->dims.size(); ++i) {
          if(auto d = std::dynamic_pointer_cast<AST::IntConst>(c->dims[i])){
            int index = d->value * dim_offset[i]; 
            std::string index_reg = new_temp();
            ir.push_back(IR::LoadImm::create(index_reg, index));

            std::string offset_reg = new_temp();
            ir.push_back(IR::Binary::create(
                offset_reg, 
                index_reg, 
                "#4",
                BinaryOp::Mul
            ));

            // 计算内存地址
            
            ir.push_back(IR::Binary::create(
                addr_reg, 
                addr_reg, 
                offset_reg,
                BinaryOp::Add
            ));

            // 加载数组元素值
            if (!p.empty()) {
              ir.push_back(IR::Load::create(p, addr_reg)); // tY = *addr_reg
            }

          }else{
            std::string index_reg = new_temp();
            auto index_ir = translateExp(c->dims[i], index_reg);
            ir.insert(ir.end(), index_ir.begin(), index_ir.end());

            std::string offset_reg = new_temp();
            
            ir.push_back(IR::LoadImm::create(offset_reg, dim_offset[i]));

            ir.push_back(IR::Binary::create(
                offset_reg, 
                offset_reg,
                index_reg, 
                BinaryOp::Mul
            ));

            std::string offset = new_temp();
            ir.push_back(IR::Binary::create(
                offset, 
                offset_reg, 
                "#4",
                BinaryOp::Mul
            ));

            // // 计算内存地址
            
            ir.push_back(IR::Binary::create(
                addr_reg, 
                addr_reg, 
                offset,
                BinaryOp::Add
            ));

            // // 加载数组元素值
            if (!p.empty()) {
              ir.push_back(IR::Load::create(p, addr_reg)); // tY = *addr_reg
            }
          }


        }
        std::reverse(c->dims.begin(), c->dims.end());
      }  

  }
  return ir;
}

// 修改4：优化赋值语句处理（translateAssignStmt）
IR::Code IRTranslator::translateAssignStmt(AST::AssignStmtPtr node) {
  IR::Code ir;
  auto lval = node->lval;
  std::string var_name = lval->ident;

  // 处理右值
  std::string val = new_temp();
  auto val_ir = translateExp(node->exp, val);
  ir.insert(ir.end(), val_ir.begin(), val_ir.end());

  if (global_vars.count(var_name)) {
    if (lval->vals.empty()) { // 标量
        std::string addr = new_temp();
        ir.push_back(IR::AddrOf::create(addr, var_name));
        ir.push_back(IR::Store::create(addr, val));
    } else { // 数组元素
        std::string base_addr = new_temp();
        ir.push_back(IR::AddrOf::create(base_addr, var_name));

        std::string index = new_temp();
        auto index_ir = translateExp(lval->vals[0], index);
        ir.insert(ir.end(), index_ir.begin(), index_ir.end());

        std::string offset = new_temp();
        ir.push_back(IR::Binary::create(offset, index, "#4", BinaryOp::Mul));

        std::string addr = new_temp();
        ir.push_back(IR::Binary::create(addr, base_addr, offset, BinaryOp::Add));

        ir.push_back(IR::Store::create(addr, val));
    }
  } else if (!lval->vals.empty()) { // 数组元素赋值
      // 获取数组维度信息

    std::string index_reg = new_temp();
    auto index_exp = std::dynamic_pointer_cast<AST::Dim>(lval->vals[0]);
    if(index_exp->dims.size() == 1){
      if (auto ic = std::dynamic_pointer_cast<AST::IntConst>(index_exp)) {
            index_reg = "#" + std::to_string(ic->value * 4);
      } else {
            // 计算索引（复用translateLVal的逻辑）
            auto flag = std::dynamic_pointer_cast<AST::LVal>(index_exp->dims[0]);
            if(flag){
              auto index_ir = translateExp(index_exp->dims[0], index_reg);
              ir.insert(ir.end(), index_ir.begin(), index_ir.end());
            }else{
              auto index_ir = translateExp(lval->vals[0], index_reg);
              ir.insert(ir.end(), index_ir.begin(), index_ir.end());
            }
            
            std::string scaled = new_temp();
            ir.push_back(IR::Binary::create(
                scaled, 
                index_reg,  
                "#4",
                BinaryOp::Mul
            ));
            index_reg = scaled;
        }

        // 计算地址
        std::string addr = new_temp();
        ir.push_back(IR::Binary::create(
            addr, 
            var_name, 
            index_reg,
            BinaryOp::Add
        ));

        // 存储值
        ir.push_back(IR::Store::create(addr, val));
    }else{
      auto c = std::dynamic_pointer_cast<AST::Dim>(lval->vals[0]);
      std::vector<int> dim_sizes;
      if (array_dims.find(var_name) != array_dims.end()) {
          dim_sizes = array_dims[var_name];
      }
      std::vector<int> reversed_dim_sizes(dim_sizes.rbegin(), dim_sizes.rend());
      //std::reverse(dim_sizes.begin(), dim_sizes.end());
      std::vector<int> dim_offset;
      for (int i = 0; i < reversed_dim_sizes.size(); ++i) {
        int result = 1;
        for(int j = 0; j < i; ++j) {
          result *= reversed_dim_sizes[j];
        }
        dim_offset.push_back(result);
        }
    
        std::reverse(c->dims.begin(), c->dims.end());
        //std::vector<int> reversed_c_dims(c->dims.begin(), c->dims.end());
        std::string addr_reg = new_temp();
        ir.push_back(IR::Assign::create(addr_reg, var_name)); // addr_reg = var_name
        for(int i = 0; i < c->dims.size(); ++i) {
          if(auto d = std::dynamic_pointer_cast<AST::IntConst>(c->dims[i])){
            int index = d->value * dim_offset[i]; 
            std::string index_reg = new_temp();
            ir.push_back(IR::LoadImm::create(index_reg, index));
        
            std::string offset_reg = new_temp();
            ir.push_back(IR::Binary::create(
                offset_reg, 
                index_reg, 
                "#4",
                BinaryOp::Mul
            ));
        
            // 计算内存地址
                    
            ir.push_back(IR::Binary::create(
                addr_reg, 
                addr_reg, 
                offset_reg,
                BinaryOp::Add
            ));
        
            // 加载数组元素值
            ir.push_back(IR::Store::create(addr_reg,val)); // tY = *addr_reg

        }else{

          std::string index_reg = new_temp();
          auto index_ir = translateExp(c->dims[i], index_reg);
          ir.insert(ir.end(), index_ir.begin(), index_ir.end());

          std::string offset_reg = new_temp();
          ir.push_back(IR::LoadImm::create(offset_reg, dim_offset[i]));

          ir.push_back(IR::Binary::create(
              offset_reg, 
              offset_reg,
              index_reg, 
              BinaryOp::Mul
          ));

          std::string offset = new_temp();
          ir.push_back(IR::Binary::create(
              offset, 
              offset_reg, 
              "#4",
              BinaryOp::Mul
          ));

          // // 计算内存地址
          
          ir.push_back(IR::Binary::create(
              addr_reg, 
              addr_reg, 
              offset,
              BinaryOp::Add
          ));

          // 加载数组元素值
          ir.push_back(IR::Store::create(addr_reg,val)); // tY = *addr_reg
        }
    }
    std::reverse(c->dims.begin(), c->dims.end());

  }
  } else { // 标量赋值
      ir.push_back(IR::Assign::create(var_name, val));
  }
  return ir;
}
