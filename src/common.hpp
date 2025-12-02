#ifndef COMMON_HPP
#define COMMON_HPP

#include <iostream>
#include <memory>
#include <string>

// 基本类型枚举
enum class BasicType { Unknown, Int, Void, Pointer };
inline constexpr const char *type_to_string(BasicType type) {
  switch (type) {
    case BasicType::Unknown:
      return "unknown";
    case BasicType::Int:
      return "int";
    case BasicType::Void:
      return "void";
    case BasicType::Pointer:
      return "pointer";
  }
  return "unknown";
}

// 二元运算符枚举
enum class BinaryOp {
  // 按照优先级排序
  Not,
  Mul, Div, Mod, 
  Add, Sub,  
  Lt, Gt, Le, Ge,  
  Eq, Ne,  
  And,  
  Or

};
inline constexpr const char *op_to_string(BinaryOp op) {
  switch (op) {
    case BinaryOp::Not: return "!";

    case BinaryOp::Add: return "+";
    case BinaryOp::Sub: return "-";
    case BinaryOp::Mul: return "*";
    case BinaryOp::Div: return "/";
    case BinaryOp::Mod: return "%";

    case BinaryOp::Lt: return "<";
    case BinaryOp::Gt: return ">";
    case BinaryOp::Le: return "<=";
    case BinaryOp::Ge: return ">=";

    case BinaryOp::Eq: return "==";
    case BinaryOp::Ne: return "!=";
    // case BinaryOp::Eq: return "EQ";
    // case BinaryOp::Ne: return "NE";
    // case BinaryOp::Lt: return "LT";
    // case BinaryOp::Gt: return "GT";
    // case BinaryOp::Le: return "LE";
    // case BinaryOp::Ge: return "GE";

    case BinaryOp::And: return "&&";
    case BinaryOp::Or: return "||";
  }
  return "unknown";
}
 
// use C++ RTTI to check the type of a shared_ptr
template <typename T, typename U>
inline bool type_of(const std::shared_ptr<U> &node) {
  return std::dynamic_pointer_cast<T>(node) != nullptr;
}

#define ASSERT(expr, msg)                                                \
  do {                                                                   \
    if (!(expr)) {                                                       \
      std::cerr << "Assertion failed at " << __FILE__ << ":" << __LINE__ \
                << " (" << #expr << "): " << msg << std::endl;           \
      std::exit(1);                                                      \
    }                                                                    \
  } while (0)

#endif  // COMMON_HPP