#ifndef AST_TREE_HPP
#define AST_TREE_HPP

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "common.hpp"
#include "semantic/type.hpp"
#include "semantic/symbol_table.hpp"
extern int yylineno;

namespace AST {

class Node;
using NodePtr = std::shared_ptr<Node>;
class Node {
 public:
  int lineno;
  TypePtr type;

  virtual std::vector<NodePtr> get_children() { return std::vector<NodePtr>(); }
  void print_tree(std::string prefix = "", std::string info_prefix = "");
  virtual std::string to_string() = 0;

  Node() : lineno(yylineno) {}
  virtual ~Node() = default;
};

class IntConst;
using IntConstPtr = std::shared_ptr<IntConst>;
class IntConst : public Node {
 public:
  int value = -1;
  IntConst(int value) : value(value) {}
  std::string to_string() override {
    return "IntConst <value: " + std::to_string(value) + ">";
  }
};


class UnaryExp;
using UnaryExpPtr = std::shared_ptr<UnaryExp>;
class UnaryExp : public Node {
 public:
  BinaryOp op;
  NodePtr exp;
  UnaryExp(BinaryOp op, NodePtr exp) : op(op), exp(exp) {}
  std::string to_string() override {
    return "UnaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {exp}; }
};

class BinaryExp;
using BinaryExpPtr = std::shared_ptr<BinaryExp>;
class BinaryExp : public Node {
 public:
  BinaryOp op;
  NodePtr left, right;
  BinaryExp(BinaryOp op, NodePtr left, NodePtr right)
      : op(op), left(left), right(right) {}
  std::string to_string() override {
    return "BinaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {left, right}; }
  //{left, right} 是 C++11 列表初始化
  //等价于以下内容
  // std::vector<NodePtr> vec;
  // vec.push_back(left);
  // vec.push_back(right);
  // return vec;

};

class FuncCall;
using FuncCallPtr = std::shared_ptr<FuncCall>;
class FuncCall : public Node {
 public:
  std::string name;
  std::vector<NodePtr> args;
  SymbolPtr symbol;
  FuncCall(char const *name) : name(name) {}
  FuncCall(NodePtr exp) { add_arg(exp); }
  void add_arg(NodePtr exp) { args.push_back(exp); }
  std::string to_string() override { return "FuncCall <name: " + name + ">"; }
  std::vector<NodePtr> get_children() override { return args; }
};

class Block;
using BlockPtr = std::shared_ptr<Block>;
class Block : public Node {
 public:
  std::vector<NodePtr> stmts;
  Block() {}
  Block(NodePtr stmt) { add_stmt(stmt); }
  void add_stmt(NodePtr stmt) { stmts.push_back(stmt); }
  std::string to_string() override { return "Block"; }
  std::vector<NodePtr> get_children() override { return stmts; }
};



class ReturnStmt;
using ReturnStmtPtr = std::shared_ptr<ReturnStmt>;
class ReturnStmt : public Node {
 public:
  NodePtr exp;
  ReturnStmt() : exp(nullptr) {}
  ReturnStmt(NodePtr exp) : exp(exp) {}
  std::string to_string() override { return "ReturnStmt"; }
  std::vector<NodePtr> get_children() override {
    return exp ? std::vector<NodePtr>{exp} : std::vector<NodePtr>();
  }
};


class Dim;
using DimPtr = std::shared_ptr<Dim>;
class Dim : public Node {
 public:
  std::vector<NodePtr> dims;
  Dim() {  }
  Dim(NodePtr dim) { add_dims(dim); }
  void add_dims(NodePtr dim) { dims.push_back(dim); }
  std::string to_string() override {
    return "Dims: " + std::to_string(dims.size());
  }
  std::vector<NodePtr> get_children() override { return dims; }
};

class ArrayInit;
using ArrayInitPtr = std::shared_ptr<ArrayInit>;
class ArrayInit : public Node {
 public:
  std::vector<NodePtr> inits;
  ArrayInit() = default;
  ArrayInit(NodePtr init) { add_init(init); }
  void add_init(NodePtr init) { inits.push_back(init); }
  std::string to_string() override {
    return "Initializers: " + std::to_string(inits.size());
  }
  std::vector<NodePtr> get_children() override { return inits; }
};

class LVal;
using LValPtr = std::shared_ptr<LVal>;
class LVal : public Node {
 public:
  std::string ident;
  std::vector<NodePtr> vals;
  SymbolPtr symbol;
  //LVal(NodePtr val) { add_vals(val); }
  void add_vals(NodePtr val) { vals.push_back(val); }
  LVal(std::string ident) : ident(ident) {}
  std::string to_string() override { 
    std::string s = "LVal <ident: " + ident;
    s += ">";
    return s; 
  }
  std::vector<NodePtr> get_children() override {
    return vals;
  }
};



class AssignStmt;
using AssignStmtPtr = std::shared_ptr<AssignStmt>;
class AssignStmt : public Node {
 public:
  LValPtr lval;
  NodePtr exp;
  AssignStmt(LValPtr lval, NodePtr exp) : lval(lval), exp(exp) {}
  std::string to_string() override { return "AssignStmt"; }
  std::vector<NodePtr> get_children() override { return {lval, exp}; }
};


// class VarDef;
// using VarDefPtr = std::shared_ptr<VarDef>;
// class VarDef : public Node {
//  public:
//   std::string ident;
//   VarDef(char const *ident) : ident(ident) {}
//   std::string to_string() override { return "VarDef <ident: " + ident + ">"; }
// };
class VarDef;
using VarDefPtr = std::shared_ptr<VarDef>;

class VarDef : public Node {
 public:
  std::string ident;
  //DimPtr dim; // 支持数组
  // NodePtr initializer;  // 可选初始化表达式
  std::vector<NodePtr> def;
  SymbolPtr symbol;
  // 构造函数增加 initializer 参数，默认为 nullptr（无初始化）
  VarDef(const char* ident)
      : ident(ident) {}

  void add_d(NodePtr d) { def.push_back(d); }

  std::string to_string() override {
    std::string s = "VarDef <ident: " + ident;
    s += ">";
    return s;
  }
  std::vector<NodePtr> get_children() override {
    return def;
  }

};

class VarDecl;
using VarDeclPtr = std::shared_ptr<VarDecl>;
class VarDecl : public Node {
 public:
  BasicType btype;
  std::vector<VarDefPtr> defs;
  VarDecl(VarDefPtr def) : btype(BasicType::Unknown) { add_def(def); }
  void add_def(VarDefPtr def) { defs.push_back(def); }
  std::string to_string() override {
    return "VarDecl <btype: " + std::string(type_to_string(btype)) + ">";
  }
  std::vector<NodePtr> get_children() override {
    return std::vector<NodePtr>(defs.begin(), defs.end());
  }
  
// 从 iter_begin 到 iter_end 之间的元素，复制到新创建的 std::vector<T>。
// defs.begin(), defs.end() 提供的是 std::vector<VarDefPtr> 的范围，
// VarDefPtr（即 std::shared_ptr<VarDef>）可以隐式转换为 NodePtr（即 std::shared_ptr<Node>），因为 VarDef 可能是 Node 的派生类。
};


class CompUnit;
using CompUnitPtr = std::shared_ptr<CompUnit>;
class CompUnit : public Node {
 public:
  std::vector<NodePtr> units;  // FuncDef or VarDecl
  CompUnit(NodePtr unit) { add_unit(unit); }
  void add_unit(NodePtr unit) { units.push_back(unit); }
  std::string to_string() override { return "CompUnit"; }
  std::vector<NodePtr> get_children() override { return units; }
};


class EmptyStmt;
using EmptyStmtPtr = std::shared_ptr<EmptyStmt>;
class EmptyStmt : public Node {
 public:
  EmptyStmt() = default;
  std::string to_string() override { return "EmptyStmt"; }
};


class IfStmt;
using IfStmtPtr = std::shared_ptr<IfStmt>;
class IfStmt : public Node {
 public:
  NodePtr cond;
  NodePtr then_stmt;
  NodePtr else_stmt; // 可能为 nullptr

  IfStmt(NodePtr cond, NodePtr then_stmt, NodePtr else_stmt = nullptr)
      : cond(cond), then_stmt(then_stmt), else_stmt(else_stmt) {}

  std::string to_string() override { return "IfStmt"; }
  
  std::vector<NodePtr> get_children() override {
    if (else_stmt)
      return {cond, then_stmt, else_stmt};
    return {cond, then_stmt};
  }
};

class WhileStmt;
using WhileStmtPtr = std::shared_ptr<WhileStmt>;
class WhileStmt : public Node {
 public:
  NodePtr cond;
  NodePtr body;

  WhileStmt(NodePtr cond, NodePtr body) : cond(cond), body(body) {}

  std::string to_string() override { return "WhileStmt"; }
  
  std::vector<NodePtr> get_children() override {
    return {cond, body};
  }
};


class Param;
using ParamPtr = std::shared_ptr<Param>;
class Param : public Node {
 public:
  BasicType btype;
  std::string ident;
  std::vector<NodePtr> params;
  Param(BasicType btype, const char* ident)
      : btype(btype), ident(ident) {
  }
  void add_param(NodePtr param) { 
    params.push_back(param); 
  }
  std::string to_string() override {
      std::string s =  "Param < type: " + std::string(type_to_string(btype)) + 
              ", name: " + ident;
      s += ">";
      return s; 
  }
  
  std::vector<NodePtr> get_children() override {
    return params;
  }
};

// 注意：需要在 FuncDef 类中添加参数列表支持
class FuncDef;
using FuncDefPtr = std::shared_ptr<FuncDef>;
class FuncDef : public Node {
 public:
  BasicType return_btype;
  std::string name;
  std::vector<ParamPtr> params; // 新增参数列表
  BlockPtr block;
  SymbolPtr symbol;
  FuncDef(BasicType return_btype, const char* name, 
         std::vector<ParamPtr> params, BlockPtr block)
      : return_btype(return_btype), 
        name(name),
        params(std::move(params)),
        //std::move(params) 将传入的 params 转换为右值引用，从而调用 std::vector 的移动构造函数，而不是拷贝构造函数。
        block(block) {}

  std::string to_string() override {
    return "FuncDef <return: " + std::string(type_to_string(return_btype)) +
           ", name: " + name + ", numparams: " + std::to_string(params.size()) + ">";
  }
  
  std::vector<NodePtr> get_children() override {
    std::vector<NodePtr> children;
    children.insert(children.end(), params.begin(), params.end());
    //vector.insert(position, first, last);
    // for (auto& param : params) {
    //   children.push_back(param);
    // }
    children.push_back(block);
    return children;
  }
};



}  // namespace AST

#endif  // AST_TREE_HPP