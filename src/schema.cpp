#include "schema.h"

namespace agent {

nlohmann::json Property::get_json() const {
  return nlohmann::json{{"name", name}, {"typeName", type_name}, {"typeId", type_id}};
}

void to_json(nlohmann::json& json, const Property& property) {
  json = property.get_json();
}

std::shared_ptr<Schema> Schema::create(rttr::type type) {
  auto schema = std::make_shared<Schema>();

  // 如果是指针或包装类型，获取原始类型
  if (type.is_pointer() || type.is_wrapper()) {
    type = type.get_raw_type();
  }

  schema->id = type.get_id();
  schema->name = type.get_name().to_string();
  schema->size = type.get_sizeof();

  schema->is_class = type.is_class();
  schema->is_template_instantiation = type.is_template_instantiation();
  schema->is_enumeration = type.is_enumeration();
  schema->is_wrapper = type.is_wrapper();
  schema->is_array = type.is_array();
  schema->is_associative_container = type.is_associative_container();
  schema->is_sequential_container = type.is_sequential_container();
  schema->is_pointer = type.is_pointer();
  schema->is_arithmetic = type.is_arithmetic();

  if (schema->is_class && !schema->is_sequential_container) {
    for (auto& prop : type.get_properties()) {
      auto& p = schema->properties.emplace_back();
      p.name = prop.get_name().to_string();
      p.type_name = prop.get_type().get_name().to_string();
      p.type_id = prop.get_type().get_raw_type().get_id();
    }
  }
  return schema;
}

nlohmann::json Schema::get_json() const {
  nlohmann::json json;
  json["id"] = id;
  json["name"] = name;
  json["isClass"] = is_class;
  json["isArray"] = is_sequential_container;
  json["isArithmetic"] = is_arithmetic;
  json["properties"] = properties;
  return json;
}

void to_json(nlohmann::json& json, const Schema& schema) {
  json = schema.get_json();
}

}  // namespace agent