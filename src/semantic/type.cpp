#include "type.hpp"

#include "common.hpp"

bool PrimitiveType::equals(const TypePtr& other) const {
  auto other_type = std::dynamic_pointer_cast<PrimitiveType>(other);
  return other_type && basic_type == other_type->basic_type;
}

// bool ArrayType::equals(const TypePtr& other) const {
//   // 判断两个数组类型是否相等
//   // tips: 先判断 other 是否是 ArrayType，然后逐个比较 element_type 和 dims
//   // tips: 对于 dims，或许可以忽略第 0 维

// #warning Not implemented: ArrayType::equals
// }


// bool ArrayType::equals(const TypePtr& other) const {
//   auto other_array = std::dynamic_pointer_cast<ArrayType>(other);
//   if (!other_array) return false;
//   if (!element_type->equals(other_array->element_type)) return false;
//   if (dims.size() != other_array->dims.size()) return false;
//   for (size_t i = 0; i < dims.size(); i++) {
//     if (dims[i] != other_array->dims[i]) return false;
//   }
//   return true;
// }

// bool ArrayType::equals(const TypePtr& other) const {
//   auto other_array = std::dynamic_pointer_cast<ArrayType>(other);
//   if (!other_array) return false;
//   if (!element_type->equals(other_array->element_type))
//     return false;
//   // 可根据需要选择是否忽略第 0 维，此处严格比较 dims 向量
//   if (dims.size() != other_array->dims.size()) return false;
//   for (size_t i = 0; i < dims.size(); i++) {
//     if (dims[i] != other_array->dims[i])
//       return false;
//   }
//   return true;
// }

bool ArrayType::equals(const TypePtr& other) const {
  auto other_array = std::dynamic_pointer_cast<ArrayType>(other);
  if (!other_array)
    return false;
  if (!element_type->equals(other_array->element_type))
    return false;
  if (dims.size() != other_array->dims.size())
    return false;
  for (size_t i = 0; i < dims.size(); i++) {
    // 如果任一边的维度是 -1，认为该维匹配（-1 表示任意尺寸）
    if (dims[i] == -1 || other_array->dims[i] == -1)
      continue;
    if (dims[i] != other_array->dims[i])
      return false;
  }
  return true;
}


bool FuncType::equals(const TypePtr& other) const {
  auto other_type = std::dynamic_pointer_cast<FuncType>(other);
  if (!other_type || !return_type->equals(other_type->return_type) ||
      param_types.size() != other_type->param_types.size()) {
    return false;
  }
  for (size_t i = 0; i < param_types.size(); i++) {
    if (!param_types[i]->equals(other_type->param_types[i])) {
      return false;
    }
  }
  return true;
}


