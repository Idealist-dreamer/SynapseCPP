#pragma once

#include "reflection.h"
#include <rttr/type.h>
#include <rttr/variant.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>

namespace agent {

struct Object {
  rttr::variant m_data;
  std::shared_ptr<Schema> m_schema;

  // 批量更新函数
  bool update_properties(const nlohmann::json& json_values);
  
  bool set_property(const std::string& prop_name, const nlohmann::json& json_value);

  nlohmann::json get_json() const;

 private:
  static nlohmann::json variant_to_json(const rttr::variant& var);
  static rttr::variant json_to_variant(const nlohmann::json& json, rttr::type type);
};

void to_json(nlohmann::json& json, const Object& obj);

}  // namespace agent