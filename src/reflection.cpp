#include "reflection.h"

namespace agent {

std::shared_ptr<Schema> ReflSystem::registry(rttr::type type) {
  if (type.is_pointer() || type.is_wrapper()) {
    type = type.get_raw_type();
  }

  auto id = type.get_id();

  if (m_schemas.find(id) != m_schemas.end()) {
    return m_schemas[id];
  }

  auto schema = Schema::create(type);
  m_schemas[id] = schema;

  if (type.is_class() && !type.is_sequential_container()) {
    for (auto& prop : type.get_properties()) {
      registry(prop.get_type());
    }
  }

  return schema;
}

nlohmann::json ReflSystem::get_all_schemas_json() const {
  nlohmann::json json = nlohmann::json::array();
  for (const auto& pair : m_schemas) {
    json.push_back(pair.second->get_json());
  }
  return json;
}

}  // namespace agent