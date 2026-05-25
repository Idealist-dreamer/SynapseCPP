#pragma once

#include <rttr/type>
#include <nlohmann/json.hpp>
#include <vector>
#include <string>
#include <memory>

namespace agent {

struct Property {
  std::string name;
  std::string type_name;
  std::uint64_t type_id;

  nlohmann::json get_json() const;
};

void to_json(nlohmann::json& json, const Property& property);

struct Schema {
  std::uint64_t id;
  std::string name;
  std::size_t size;

  bool is_class;
  bool is_template_instantiation;
  bool is_enumeration;
  bool is_wrapper;
  bool is_array;
  bool is_associative_container;
  bool is_sequential_container;
  bool is_pointer;
  bool is_arithmetic;

  std::vector<Property> properties;

  nlohmann::json get_json() const;
  static std::shared_ptr<Schema> create(rttr::type type);
};

void to_json(nlohmann::json& json, const Schema& schema);

}  // namespace agent