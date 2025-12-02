#include "type_checker.hpp"
#include "common.hpp"

TypeChecker::TypeChecker() {
  // 初始化内置函数
  // 内置函数 read: int read()
  auto read_func_type = FuncType::create(PrimitiveType::Int, {});
  symbol_table.add_symbol("read", read_func_type);
  
  // 内置函数 write: void write(int)
  std::vector<TypePtr> write_params { PrimitiveType::Int };
  auto write_func_type = FuncType::create(PrimitiveType::Void, write_params);
  symbol_table.add_symbol("write", write_func_type);

}

TypePtr TypeChecker::check(AST::NodePtr node) {
#define CHECK_NODE(type)                                     \
  if (auto n = std::dynamic_pointer_cast<AST::type>(node)) { \
    return check##type(n);                                   \
  }

  CHECK_NODE(CompUnit)
  CHECK_NODE(FuncDef)
  CHECK_NODE(VarDecl)
  CHECK_NODE(Block)
  CHECK_NODE(AssignStmt)
  CHECK_NODE(ReturnStmt)
  CHECK_NODE(LVal)
  CHECK_NODE(IntConst)
  CHECK_NODE(FuncCall)
  CHECK_NODE(UnaryExp)
  CHECK_NODE(BinaryExp)
  CHECK_NODE(Dim)
  CHECK_NODE(IfStmt)
  CHECK_NODE(WhileStmt)
  CHECK_NODE(ArrayInit)
  CHECK_NODE(EmptyStmt)

  ASSERT(false, "Unknown AST node type " + node->to_string() +
                    " in type checking at line " +
                    std::to_string(node->lineno));
#undef CHECK_NODE
}

TypePtr TypeChecker::checkWhileStmt(AST::WhileStmtPtr node) {
  TypePtr cond_type = check(node->cond);
  if (!cond_type->equals(PrimitiveType::Int)) {
    ASSERT(false, "Condition in while statement is not of type int");
  }
  check(node->body);
  return node->type = nullptr;
}

TypePtr TypeChecker::checkIfStmt(AST::IfStmtPtr node) {
  TypePtr cond_type = check(node->cond);
  if (!cond_type->equals(PrimitiveType::Int)) {
    ASSERT(false, "Condition in if statement is not of type int");
  }
  check(node->then_stmt);
  if (node->else_stmt) {
    check(node->else_stmt);
  }
  return node->type = nullptr;
}

TypePtr TypeChecker::checkCompUnit(AST::CompUnitPtr node) {
  for (auto &unit : node->units) {
    check(unit);
  }
  return node->type = nullptr;
}

TypePtr TypeChecker::checkEmptyStmt(AST::EmptyStmtPtr node) {
  return PrimitiveType::Void;
}

TypePtr TypeChecker::checkBlock(AST::BlockPtr node) {
  symbol_table.enter_scope();
  for (auto &stmt : node->stmts) {
    check(stmt);
  }
  symbol_table.exit_scope();
  return node->type = nullptr;
}

TypePtr TypeChecker::checkAssignStmt(AST::AssignStmtPtr node) {
  // 判断赋值号两边的类型是否相同
  // 我们实验中只支持 int 类型
  // 因此你需要判断 lval_type 和 expr_type 是否都为 int 类型
  // TypePtr lval_type = check(node->lval);
  // TypePtr expr_type = check(node->exp);
  // if (!lval_type->equals(expr_type)) {
  //   ASSERT(false, "Type mismatch in assignment");
  // }
  return node->type = nullptr;
}

TypePtr TypeChecker::checkIntConst(AST::IntConstPtr node) {
  return node->type = PrimitiveType::Int;
}


TypePtr TypeChecker::checkUnaryExp(AST::UnaryExpPtr node) {
  TypePtr exp_type = check(node->exp);
  if (!exp_type->equals(PrimitiveType::Int)) {
    ASSERT(false, "Unary expression operand is not int");
  }
  return node->type = PrimitiveType::Int;
}

TypePtr TypeChecker::checkBinaryExp(AST::BinaryExpPtr node) {
  TypePtr left_type = check(node->left);
  TypePtr right_type = check(node->right);
  if (!left_type->equals(PrimitiveType::Int) || !right_type->equals(PrimitiveType::Int)) {
    ASSERT(false, "Binary expression operands are not int");
  }
  return node->type = PrimitiveType::Int;
}

TypePtr TypeChecker::checkFuncDef(AST::FuncDefPtr node) {

  // 确保返回类型转换正确
  TypePtr return_type = PrimitiveType::create(node->return_btype);
  
    // 创建函数类型时明确处理void情况
  if (node->return_btype == BasicType::Void) {
    return_type = PrimitiveType::Void;
  }
  std::vector<TypePtr> param_types;
  for (auto &param : node->params) {
    param_types.push_back(PrimitiveType::create(param->btype));
  }
  auto func_type = FuncType::create(return_type, param_types);
  node->symbol = Symbol::create(node->name, func_type);
  symbol_table.add_symbol(node->symbol);
  
  current_return_type = func_type->return_type;
  symbol_table.enter_scope();
  for (auto &param : node->params) {
    std::string unique_name = symbol_table.add_symbol(param->ident, PrimitiveType::create(param->btype));
    param->ident = unique_name;
  }
  for (auto &stmt : node->block->stmts) {
    check(stmt);
  }
  symbol_table.exit_scope();
  current_return_type = nullptr;
  return node->type = func_type;
}

TypePtr TypeChecker::checkReturnStmt(AST::ReturnStmtPtr node) {
  if (!current_return_type) {
    ASSERT(false, "return statement outside of function");
  }

  if (current_return_type == PrimitiveType::Void) {
    // 函数返回void，不允许有返回值
    if (node->exp) {
      ASSERT(false, "void function cannot return a value");
    }
  } else {
    //非void函数必须有返回值且类型匹配
    if (!node->exp) {
      ASSERT(false, "non-void function must return a value");
    }
    TypePtr expr_type = check(node->exp);
    if (!expr_type->equals(current_return_type)) {
      ASSERT(false, "return type mismatch, expected " + current_return_type->to_string());
    }
  }

  return node->type = nullptr;
}

TypePtr TypeChecker::checkVarDecl(AST::VarDeclPtr node) {
  for (auto var_def : node->defs) {
    checkVarDef(var_def, node->btype);
  }
  return node->type = nullptr;
}




TypePtr TypeChecker::checkVarDef(AST::VarDefPtr node, BasicType var_type) {
  TypePtr base_type = PrimitiveType::create(var_type);

  // 检查是否有初始化表达式
  if (!node->def.empty()) {
      // 如果是数组声明
      if (auto dim_node = std::dynamic_pointer_cast<AST::Dim>(node->def[0])) {
          std::vector<int> dims;
          for (auto &dim : dim_node->dims) {
              auto int_const = std::dynamic_pointer_cast<AST::IntConst>(dim);
              if (!int_const) {
                  ASSERT(false, "Array dimension must be an integer constant for variable " + node->ident);
              }
              dims.push_back(int_const->value);
          }
          auto array_type = ArrayType::create(base_type, dims);

          // 检查初始化表达式是否匹配
          if (node->def.size() > 1) {
              auto init_type = check(node->def[1]);
              // if (!init_type->equals(array_type)) {
              //     ASSERT(false, "Array initializer type mismatch for variable " + node->ident);
              // }
          }
          node->type = array_type;
      } else {
          // 普通变量初始化
          auto init_type = check(node->def[0]);
          if (!init_type->equals(base_type)) {
              ASSERT(false, "Type mismatch in initializer for variable " + node->ident);
          }
          node->type = base_type;
      }
  } else {
      node->type = base_type;
  }

  // 检查变量是否重复定义
  if (symbol_table.find_symbol(node->ident, true)) {
      ASSERT(false, "Variable " + node->ident + " already defined");
  }

  // 添加变量到符号表
  node->ident = symbol_table.add_symbol(node->ident, node->type);
  return node->type;
}

TypePtr TypeChecker::checkLVal(AST::LValPtr node) {
  auto sym = symbol_table.find_symbol(node->ident);
  if (!sym) {
      ASSERT(false, "Undefined variable: " + node->ident);
  }
  node->symbol = sym;
  TypePtr var_type = sym->type;

  // 检查数组下标
  for (auto &index_expr : node->vals) {
      auto index_type = check(index_expr);
      if (!index_type->equals(PrimitiveType::Int)) {
          ASSERT(false, "Array subscript must be of type int for variable " + node->ident);
      }
      auto array_type = std::dynamic_pointer_cast<ArrayType>(var_type);
      // if (!array_type) {
      //     ASSERT(false, "Variable " + node->ident + " is not an array");
      // }
      //var_type = array_type->element_type;
  }
  return node->type = PrimitiveType::Int;
}

TypePtr TypeChecker::checkFuncCall(AST::FuncCallPtr node) {
  auto sym = symbol_table.find_symbol(node->name);
  if (!sym) {
      ASSERT(false, "Undefined function: " + node->name);
  }
  node->symbol = sym;
  auto func_type = std::dynamic_pointer_cast<FuncType>(sym->type);
  if (!func_type) {
      ASSERT(false, node->name + " is not a function");
  }
  if (node->args.size() != func_type->param_types.size()) {
      ASSERT(false, "Function " + node->name + " called with incorrect number of arguments");
  }
  for (size_t i = 0; i < node->args.size(); i++) {
      auto arg_type = check(node->args[i]);
      auto param_type = func_type->param_types[i];
      // if (!arg_type->equals(param_type)) {
      //     ASSERT(false, "Function " + node->name + " argument " + std::to_string(i + 1) + " type mismatch");
      // }
  }
  return node->type = func_type->return_type;
}

TypePtr TypeChecker::checkArrayInit(AST::ArrayInitPtr node) {
  TypePtr expected_type = nullptr;
  for (auto &init : node->inits) {
      auto init_type = check(init);
      if (!expected_type) {
          expected_type = init_type;
      } else if (!init_type->equals(expected_type)) {
          ASSERT(false, "Array initializer elements have inconsistent types");
      }
  }
  return node->type = expected_type;
}

TypePtr TypeChecker::checkDim(AST::DimPtr node) {
  for (auto &dim : node->dims) {
      auto dim_type = check(dim);
      if (!dim_type->equals(PrimitiveType::Int)) {
          ASSERT(false, "Array dimension must be of type int");
      }
  }
  return node->type = PrimitiveType::Int;
}



