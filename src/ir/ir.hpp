#ifndef IR_IR_HPP
#define IR_IR_HPP
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <vector>
#include "common.hpp"

namespace IR {

class Node; 
using NodePtr = std::shared_ptr<Node>;
class Node { 
public: 
  virtual std::string to_string() const=0; 
  virtual ~Node()=default; 
};

class Function; 
using FunctionPtr = std::shared_ptr<Function>;
class Function: public Node { 
public:
  std::string name;
  explicit Function(std::string n):name(n){}
  // explicit 阻止了隐式类型转换，只允许显式调用构造函数。
  static FunctionPtr create(std::string n){ 
    return std::make_shared<Function>(n);
  }  
  // 静态成员函数与类的实例无关，它可以直接通过类名调用
  std::string to_string()const override{
    return "FUNCTION "+ name + ":";
  } 
};

// 函数参数声明
class Param; 
using ParamPtr = std::shared_ptr<Param>;
class Param: public Node { 
public:
  std::string x;
  explicit Param(std::string v):x(v){}
  static ParamPtr create(std::string v){
    return std::make_shared<Param>(v);
  }  
  std::string to_string()const override{
    return "PARAM "+ x;
  } 
};

// 定义标签l
class Label; 
using LabelPtr = std::shared_ptr<Label>;
class Label: public Node { 
public:
  std::string label;
  explicit Label(std::string l):label(l){}
  static LabelPtr create(std::string l){
    return std::make_shared<Label>(l);
  }  
  std::string to_string()const override{
    return "LABEL " + label + ":";
  } 
};

class Goto; 
using GotoPtr = std::shared_ptr<Goto>;
class Goto: public Node{ 
public:
  std::string label;
  explicit Goto(std::string l):label(l){}
  static GotoPtr create(std::string l){
    return std::make_shared<Goto>(l);
  }  
  std::string to_string()const override{
    return "GOTO "+label;
  } 
};

class LoadImm; 
using LoadImmPtr = std::shared_ptr<LoadImm>;
class LoadImm: public Node{ 
public:
  std::string x; 
  int k;
  explicit LoadImm(std::string v,int c):x(v),k(c){}
  static LoadImmPtr create(std::string v,int c){
    return std::make_shared<LoadImm>(v,c);
  }  
  std::string to_string()const override{
    return x + " = #" + std::to_string(k);
  } 
};

class Assign; 
using AssignPtr = std::shared_ptr<Assign>;
class Assign: public Node{ 
public:
  std::string x,y;
  explicit Assign(std::string a,std::string b):x(a),y(b){}
  static AssignPtr create(std::string a,std::string b){
    return std::make_shared<Assign>(a,b);
  }  
  std::string to_string()const override{
    return x + " = " + y;
  } 
};

class Binary; 
using BinaryPtr = std::shared_ptr<Binary>;
class Binary: public Node{ 
public:
  std::string x,y,z; 
  BinaryOp op;
  // 初始化要与变量保持一致，否则会有warning
  explicit Binary(std::string a,std::string b,std::string c,BinaryOp o):x(a),y(b),z(c),op(o){}
  static BinaryPtr create(std::string a,std::string b,std::string c,BinaryOp o){
    return std::make_shared<Binary>(a,b,c,o);
  }  
  std::string to_string()const override{return x+" = "+y+" "+op_to_string(op)+" "+z;} };

class Unary; 
using UnaryPtr = std::shared_ptr<Unary>;
class Unary: public Node{ 
public:
  std::string x,y; 
  BinaryOp op;
  explicit Unary(std::string a,std::string b,BinaryOp o):x(a),y(b),op(o){}
  static UnaryPtr create(std::string a,std::string b,BinaryOp o){
    return std::make_shared<Unary>(a,b,o);
  }  
  std::string to_string()const override{
    return x + " = " + op_to_string(op) + " " + y;
  } 
};

class Call; 
using CallPtr = std::shared_ptr<Call>;
class Call: public Node{ 
public:
  std::string func,x;
  explicit Call(std::string f):func(f),x(""){}
  explicit Call(std::string v,std::string f):func(f),x(v){}
  static CallPtr create(std::string f){
    return std::make_shared<Call>(f);
  }  
  static CallPtr create(std::string v,std::string f){
    return std::make_shared<Call>(v,f);
  }  
  std::string to_string()const override{
    if(x.empty())
      return "CALL "+func;
    return x + " = CALL " + func;
  } 
};

class Arg; 
using ArgPtr = std::shared_ptr<Arg>;
class Arg: public Node{ 
public:
  std::string x; 
  explicit Arg(std::string v):x(v){}
  static ArgPtr create(std::string v){
    return std::make_shared<Arg>(v);
  }  
  std::string to_string()const override{
    return "ARG "+x;
  } 
};

class Return; 
using ReturnPtr = std::shared_ptr<Return>;
class Return: public Node{ 
public:
  std::string x;
  explicit Return(std::string v=""):x(v){}
  static ReturnPtr create(std::string v=""){
    return std::make_shared<Return>(v);
  }  
  std::string to_string()const override{
    if(x.empty())
      return "RETURN";
    return "RETURN "+x;
  } 
};

class CondGoto; 
using CondGotoPtr = std::shared_ptr<CondGoto>;
class CondGoto : public Node {
public:
  // 目标标签
  std::string label;
  // 左操作数
  std::string lhs;
  // 关系运算符
  BinaryOp op;
  // 右操作数
  std::string rhs;

  explicit CondGoto(std::string l, std::string left, BinaryOp o, std::string right)
    : label(std::move(l))
    , lhs(std::move(left))
    , op(o)
    , rhs(std::move(right))
  {}

  static CondGotoPtr create(const std::string &l,
                            const std::string &left,
                            BinaryOp o,
                            const std::string &right) {
    return std::make_shared<CondGoto>(l, left, o, right);
  }

  std::string to_string() const override {
    return "IF " 
         + lhs 
         + " " 
         + op_to_string(op) 
         + " " 
         + rhs 
         + " GOTO " 
         + label;
  }
};

class Store; 
using StorePtr = std::shared_ptr<Store>;
class Store : public Node {
public:
  std::string addr;
  std::string value;

  explicit Store(std::string addr, std::string value) : addr(addr), value(value) {}

  static StorePtr create(const std::string &addr, const std::string &value) {
    return std::make_shared<Store>(addr, value);
  }

  std::string to_string() const override {
    return "*" + addr + " = " + value;
  }
};

class Load; 
using LoadPtr = std::shared_ptr<Load>;
class Load : public Node {
public:
    std::string x;
    std::string addr;

    explicit Load(std::string x, std::string addr) : x(x), addr(addr) {}

    static LoadPtr create(const std::string &x, const std::string &addr) {
        return std::make_shared<Load>(x, addr);
    }

    std::string to_string() const override {
        return x + " = *" + addr;
    }
};


class Dec; using DecPtr = std::shared_ptr<Dec>;
class Dec : public Node {
 public:
  std::string name;
  int size;  // 以字节为单位的大小

  explicit Dec(const std::string& n, int s) : name(n), size(s) {}

  static DecPtr create(const std::string& n, int s) {
    return std::make_shared<Dec>(n, s);
  }

  std::string to_string() const override {
    return "DEC " + name + " #" + std::to_string(size);
  }
};


// class GlobalVar; 
// using GlobalVarPtr = std::shared_ptr<GlobalVar>;
// class GlobalVar : public Node {
// public:
//     std::string name;
//     int size;

//     explicit GlobalVar(std::string n, int s)
//         : name(n), size(s){}

//     static GlobalVarPtr create(std::string n, int s) {
//         return std::make_shared<GlobalVar>(n, s);
//     }

//     std::string to_string() const override {
//         std::string s = "GLOBAL " + name + ": #" + std::to_string(size);
//         return s;
//     }
// };

class GlobalVar; 
using GlobalVarPtr = std::shared_ptr<GlobalVar>;
class GlobalVar : public Node {
  public:
    std::string name;
    int size;
    int init_value;  // 必须添加此字段

    // explicit GlobalVar(std::string n, int s)
    //     : name(n), size(s){}
  
    explicit GlobalVar(std::string name, int size, int init)
      : name(std::move(name)), size(size), init_value(init) {}
  
    static std::shared_ptr<GlobalVar> create(std::string name, int size, int init = 0) {
      return std::make_shared<GlobalVar>(name, size, init);
    }

    // static GlobalVarPtr create(std::string n, int s) {
    //     return std::make_shared<GlobalVar>(n, s);
    // }
  
    std::string to_string() const override {
      return "GLOBAL " + name + ": #" + std::to_string(size) + " = #" + std::to_string(init_value); 
    }
};

class AddrOf; 
using AddrOfPtr = std::shared_ptr<AddrOf>;
class AddrOf : public Node {
public:
    std::string x;
    std::string var;

    explicit AddrOf(std::string x, std::string var) : x(x), var(var) {}

    static AddrOfPtr create(std::string x, std::string var) {
        return std::make_shared<AddrOf>(x, var);
    }

    std::string to_string() const override {
        return x + " = &" + var;
    }
};

using Code = std::list<std::shared_ptr<Node>>;

}


inline std::ostream &operator<<(std::ostream &os,const IR::Code &c){
  for(auto &n:c){
    if (auto f = std::dynamic_pointer_cast<IR::Function>(n)) 
        os << f->to_string() << "\n";
    else if (auto l = std::dynamic_pointer_cast<IR::Label>(n)) 
        os << "  " << l->to_string() << "\n";
    else if (auto cg = std::dynamic_pointer_cast<IR::CondGoto>(n)) 
        os << "    " << cg->to_string() << "\n";
    else if (auto g = std::dynamic_pointer_cast<IR::Goto>(n)) 
        os << "    " << g->to_string() << "\n";
    else if (auto p = std::dynamic_pointer_cast<IR::Param>(n)) 
        os << "    " << p->to_string() << "\n";
    else if (auto i = std::dynamic_pointer_cast<IR::LoadImm>(n)) 
        os << "    " << i->to_string() << "\n";
    else if (auto a = std::dynamic_pointer_cast<IR::Assign>(n)) 
        os << "    " << a->to_string() << "\n";
    else if (auto b = std::dynamic_pointer_cast<IR::Binary>(n)) 
        os << "    " << b->to_string() << "\n";
    else if (auto u = std::dynamic_pointer_cast<IR::Unary>(n)) 
        os << "    " << u->to_string() << "\n";
    else if (auto c = std::dynamic_pointer_cast<IR::Call>(n)) 
        os << "    " << c->to_string() << "\n";
    else if (auto d = std::dynamic_pointer_cast<IR::Arg>(n)) 
        os << "    " << d->to_string() << "\n";  // Corrected
    else if (auto e = std::dynamic_pointer_cast<IR::Return>(n)) 
        os << "    " << e->to_string() << "\n";  // Corrected
    else if (auto f = std::dynamic_pointer_cast<IR::Store>(n)) 
        os << "    " << f->to_string() << "\n";  // Corrected
    else if (auto g = std::dynamic_pointer_cast<IR::Load>(n)) 
        os << "    " << g->to_string() << "\n";  // Corrected
    else if (auto h = std::dynamic_pointer_cast<IR::Dec>(n)) 
        os << "    " << h->to_string() << "\n";  // Corrected
    else if (auto i = std::dynamic_pointer_cast<IR::GlobalVar>(n)) 
        os << "    " << i->to_string() << "\n";  // Added GlobalVar handling
    else if (auto j = std::dynamic_pointer_cast<IR::AddrOf>(n)) 
        os << "    " << j->to_string() << "\n";  // Added AddrOf handling
    else 
        os << "    " << n->to_string() << "\n";
  }
  return os;
}



#endif