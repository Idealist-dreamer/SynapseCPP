#pragma once

#include "schema.h"
#include <unordered_map>

namespace agent {

class ReflSystem {
 public:
  std::shared_ptr<Schema> registry(rttr::type type);

  nlohmann::json get_all_schemas_json() const;

 private:
  std::unordered_map<std::uint64_t, std::shared_ptr<Schema>> m_schemas;
};

}  // namespace agent