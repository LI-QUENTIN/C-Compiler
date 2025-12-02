#include "symbol_table.hpp"
#include "common.hpp"
#include <iostream>

Symbol::Symbol(std::string name, TypePtr type) : name(name), type(type) {
  // 对于非函数类型符号（非 FuncType），unique_name 在添加时生成
  unique_name = "";
}

// std::string SymbolTable::add_symbol(SymbolPtr symbol) {
//   // 对于非函数类型符号生成 unique_name
//   if (!std::dynamic_pointer_cast<FuncType>(symbol->type)) {
//     symbol->unique_name = symbol->name + "_" + std::to_string(local_counter++);
//   } else {
//     symbol->unique_name = symbol->name;
//   }
//   scopes.back()[symbol->name] = symbol;
//   return symbol->unique_name;
// }


std::string SymbolTable::add_symbol(SymbolPtr symbol) {
  // if (scopes.empty()) {
  //   scopes.emplace_back();
  // }
  auto &current_scope = scopes.back();
  // if (current_scope.find(symbol->name) != current_scope.end()) {
  //   ASSERT(false, "Symbol " + symbol->name + " already defined in current scope");
  // }
  symbol->unique_name = symbol->name + "_" + std::to_string(local_counter++);
  current_scope[symbol->name] = symbol;
  return symbol->unique_name;
}

SymbolPtr SymbolTable::find_symbol(std::string name, bool in_current_scope) const {
  if (in_current_scope) {
    auto it = scopes.back().find(name);
    if (it != scopes.back().end())
      //std::cout << it->second <<std::endl;
      return it->second;
  } else {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
      auto found = it->find(name);
      if (found != it->end())
        //std::cout << found->second <<std::endl;
        return found->second;
    }
  }
  return nullptr;
}


// void SymbolTable::enter_scope() {
//   scopes.push_back(std::unordered_map<std::string, SymbolPtr>());
// }

void SymbolTable::enter_scope() {
  scopes.emplace_back();
}

// void SymbolTable::exit_scope() {
//   if (scopes.size() > 1) {
//     scopes.pop_back();
//   } else {
//     std::cerr << "Warning: Attempt to exit global scope." << std::endl;
//   }
// }

void SymbolTable::exit_scope() {
  // if (scopes.empty()) {
  //   ASSERT(false, "No scope to exit");
  // }
  scopes.pop_back();
}

SymbolTable::SymbolTable() : local_counter(0) {
  // 初始化全局作用域
  enter_scope();
}



