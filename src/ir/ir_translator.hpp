#ifndef IR_IR_TRANSLATOR_HPP
#define IR_IR_TRANSLATOR_HPP

#include <memory>
#include <vector>
#include <string>
#include <set>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>  // 需要包含这个头文件才能使用 std::any_of

#include "ast/tree.hpp"
#include "ir/ir.hpp"

class IRTranslator {
public:
  // 参数名只在函数定义中是必须的，而在声明中只需要提供类型即可。
  // IR::Code translate(AST::NodePtr n); 可以省略 n
  IR::Code translate(AST::NodePtr);
  IR::Code translateExp(AST::NodePtr, const std::string &);
private:
  IR::Code translateCompUnit(AST::CompUnitPtr);
  IR::Code translateFuncDef(AST::FuncDefPtr);
  IR::Code translateBlock(AST::BlockPtr);
  IR::Code translateVarDecl(AST::VarDeclPtr);
  IR::Code translateVarDef(AST::VarDefPtr);
  IR::Code translateAssignStmt(AST::AssignStmtPtr);
  IR::Code translateReturnStmt(AST::ReturnStmtPtr);
  IR::Code translateLVal(AST::LValPtr, const std::string &);
  IR::Code translateBinaryExp(AST::BinaryExpPtr, const std::string &);
  IR::Code translateUnaryExp(AST::UnaryExpPtr, const std::string &);
  IR::Code translateFuncCall(AST::FuncCallPtr, const std::string &);
  IR::Code translateIntConst(AST::IntConstPtr, const std::string &);
  IR::Code translateEmptyStmt(AST::EmptyStmtPtr);
  IR::Code translateIfStmt(AST::IfStmtPtr);
  IR::Code translateWhileStmt(AST::WhileStmtPtr);
  IR::Code translateArrayInit(AST::ArrayInitPtr, const std::string &);
  IR::Code translateDim(AST::DimPtr, const std::string &);
  IR::Code translateGlobalVarDecl(AST::VarDeclPtr);
  IR::Code translateGlobalVarDef(AST::VarDefPtr);

  // 创建一个临时变量
  int cnt = 0;
  std::string new_temp();
  std::set<std::string> global_vars;
  std::unordered_map<std::string, std::vector<int>> array_dims;
  //记录当前数组初始化的进度
  int current_offset = 0;
  // 当前多维数组的最后一个维度
  int current_dim = 0;
  // 进入代码块，保存临时变量
  class ScopeManager {
    public:
        void enter_scope() { 
          scopes_.push_back({}); 
        }
        void exit_scope() { scopes_.pop_back(); }
        void add_var(const std::string& var) { scopes_.back().insert(var); }
        bool is_local(const std::string& var) {
            return std::any_of(scopes_.rbegin(), scopes_.rend(), 
                [&](const auto& s){ return s.count(var); });
        }
    private:
        std::vector<std::unordered_set<std::string>> scopes_;
    } scope_manager;
};


#endif