#ifndef SEMANTIC_SYMBOL_TABLE_HPP
#define SEMANTIC_SYMBOL_TABLE_HPP

// #include <memory>
// #include <string>
// #include <unordered_map>
// #include <vector>

// #include "type.hpp"

// class Symbol;
// using SymbolPtr = std::shared_ptr<Symbol>;
// class Symbol {
//  public:
//   /// @brief The name of the symbol
//   std::string name;
//   /// @brief The unique name of the symbol
//   std::string unique_name;
//   /// @brief The type of the symbol
//   TypePtr type;
//   Symbol(std::string name, TypePtr type);
//   static SymbolPtr create(std::string name, TypePtr type) {
//     return std::make_shared<Symbol>(name, type);
//   }
// };

// class SymbolTable {
//  public:
//   /// @brief Add a symbol to the table and return the unique name of the symbol
//   /// @param symbol The symbol to add
//   /// @return The unique name of the symbol
//   std::string add_symbol(SymbolPtr symbol);

//   /// @brief Add a symbol to the table and return the unique name of the symbol
//   /// @param name The name of the symbol
//   /// @param type The type of the symbol
//   /// @return The unique name of the symbol
//   std::string add_symbol(std::string name, TypePtr type) {
//     return add_symbol(Symbol::create(name, type));
//   }

//   /// @brief Find a symbol by name
//   /// @param name The name of the symbol
//   /// @return The symbol if found, nullptr otherwise
//   SymbolPtr find_symbol(std::string name) const;

//   /// @brief Enter a new scope
//   void enter_scope();

//   /// @brief Exit the current scope
//   void exit_scope();

//  private:
// #warning Not implemented: SymbolTable
// };



#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "type.hpp"

class Symbol;
using SymbolPtr = std::shared_ptr<Symbol>;
class Symbol {
 public:
  std::string name;         // 原始名称
  std::string unique_name;  // 唯一名称
  TypePtr type;
  Symbol(std::string name, TypePtr type);
  static SymbolPtr create(std::string name, TypePtr type) {
    return std::make_shared<Symbol>(name, type);
  }
};

class SymbolTable {
 public:
  SymbolTable();
  // 添加符号，并返回生成的 unique name
  std::string add_symbol(SymbolPtr symbol);
  std::string add_symbol(std::string name, TypePtr type) {
    return add_symbol(Symbol::create(name, type));
  }
  // 查找符号；参数 in_current_scope 为 true 表示仅在当前作用域查找
  SymbolPtr find_symbol(std::string name, bool in_current_scope = false) const;
  // 进入新作用域
  void enter_scope();
  // 退出当前作用域
  void exit_scope();
 private:
  // 作用域栈，每个作用域为名称到符号的映射
  std::vector<std::unordered_map<std::string, SymbolPtr>> scopes;
  // 计数器，用于生成局部变量的唯一名称
  int local_counter;
};








#endif  // SEMANTIC_SYMBOL_TABLE_HPP