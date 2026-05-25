#include "object.h"
#include <iostream>

namespace agent {

bool Object::update_properties(const nlohmann::json& json_values) {
  if (!json_values.is_object())
    return false;

  bool all_success = true;
  for (auto it = json_values.begin(); it != json_values.end(); ++it) {
    if (!set_property(it.key(), it.value())) {
      all_success = false;
    }
  }
  return all_success;
}

bool Object::set_property(const std::string& prop_name, const nlohmann::json& json_value) {
  rttr::instance inst(m_data);
  rttr::type type = inst.get_derived_type();
  rttr::property prop = type.get_property(prop_name);

  if (!prop.is_valid()) {
    std::cerr << "[set_property] Property not found: " << prop_name << " in type: " << type.get_name().to_string() << std::endl;
    return false;
  }

  rttr::type prop_type = prop.get_type();
  std::cerr << "[set_property] Setting property: " << prop_name << ", prop_type: " << prop_type.get_name().to_string() << std::endl;

  // 【核心修复】容器特化处理：直接修改已有的容器内存，避免 type.create() 失败
  if (prop_type.is_sequential_container() && json_value.is_array()) {
    rttr::variant current_val = prop.get_value(inst);
    auto view = current_val.create_sequential_view();
    if (view.is_valid()) {
      rttr::type element_type = view.get_value_type();
      std::cerr << "[set_property] Container element type: " << element_type.get_name().to_string() << std::endl;
      
      view.set_size(json_value.size());  // 根据传入的数组大小重置容器尺寸
      size_t i = 0;
      for (const auto& item : json_value) {
        rttr::variant elem_var = json_to_variant(item, element_type);
        if (elem_var.is_valid()) {
          std::cerr << "[set_property] Element " << i << " created successfully, type: " << elem_var.get_type().get_name().to_string() << std::endl;
          view.set_value(i, elem_var);
        } else {
          std::cerr << "[set_property] Element " << i << " creation FAILED for type: " << element_type.get_name().to_string() << std::endl;
        }
        i++;
      }
      bool result = prop.set_value(inst, current_val);  // 写回对象
      std::cerr << "[set_property] Write back result: " << result << std::endl;
      return result;
    } else {
      std::cerr << "[set_property] Sequential view is NOT valid" << std::endl;
    }
  }

  // 基本类型走默认逻辑
  rttr::variant var = json_to_variant(json_value, prop_type);
  if (var.is_valid()) {
    return prop.set_value(inst, var);
  }
  
  std::cerr << "[set_property] Type mismatch for property: " << prop_name << std::endl;
  return false;
}

nlohmann::json Object::get_json() const {
  nlohmann::json json;
  json["id"] = m_schema->id;
  json["name"] = m_schema->name;
  json["data"] = variant_to_json(m_data);
  return json;
}

void to_json(nlohmann::json& json, const Object& obj) {
  json = obj.get_json();
}

nlohmann::json Object::variant_to_json(const rttr::variant& var) {
  if (!var.is_valid())
    return nullptr;

  rttr::type type = var.get_type();

  // 1. 如果是原始指针类型，使用 rttr::instance 解引用
  if (type.is_pointer()) {
    // 创建 instance 来解引用指针
    rttr::instance inst(var);
    rttr::type derivedType = inst.get_derived_type();

    // 遍历指针指向对象的属性
    nlohmann::json obj = nlohmann::json::object();
    for (auto& prop : derivedType.get_properties()) {
      rttr::variant propVar = prop.get_value(inst);
      if (propVar.is_valid()) {
        obj[prop.get_name().to_string()] = variant_to_json(propVar);
      }
    }
    return obj;
  }

  // 2. 如果是包装类型（如 std::shared_ptr），提取出底层的实际值
  if (type.is_wrapper()) {
    rttr::variant extracted = var.extract_wrapped_value();
    if (extracted.is_valid()) {
      return variant_to_json(extracted);
    }
    return nullptr;
  }

  // 3. 算术类型或字符串
  if (type.is_arithmetic() || type == rttr::type::get<std::string>()) {
    if (type == rttr::type::get<int>())
      return var.get_value<int>();
    if (type == rttr::type::get<float>())
      return var.get_value<float>();
    if (type == rttr::type::get<double>())
      return var.get_value<double>();
    if (type == rttr::type::get<bool>())
      return var.get_value<bool>();
    if (type == rttr::type::get<std::string>())
      return var.get_value<std::string>();

    // 扩充更多 EDA 场景常用的整型类型
    if (type == rttr::type::get<unsigned int>())
      return var.get_value<unsigned int>();
    if (type == rttr::type::get<long>())
      return var.get_value<long>();
    if (type == rttr::type::get<unsigned long>())
      return var.get_value<unsigned long>();
    if (type == rttr::type::get<long long>())
      return var.get_value<long long>();
    if (type == rttr::type::get<unsigned long long>())
      return var.get_value<unsigned long long>();
  }

  // 4. 数组/容器类型
  if (type.is_sequential_container()) {
    auto view = var.create_sequential_view();
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& item : view) {
      // 递归处理数组内的元素
      arr.push_back(variant_to_json(item));
    }
    return arr;
  }

  // 5. 类对象（递归遍历属性）
  if (type.is_class()) {
    nlohmann::json obj = nlohmann::json::object();
    rttr::instance inst(var);
    for (auto& prop : type.get_properties()) {
      rttr::variant propVar = prop.get_value(inst);
      if (propVar.is_valid()) {
        obj[prop.get_name().to_string()] = variant_to_json(propVar);
      }
    }
    return obj;
  }

  return "Unsupported Type";
}

rttr::variant Object::json_to_variant(const nlohmann::json& json, rttr::type type) {
  // 处理基本的写操作转换
  if (type == rttr::type::get<int>() && json.is_number_integer())
    return json.get<int>();
  if (type == rttr::type::get<float>() && json.is_number_float())
    return json.get<float>();
  if (type == rttr::type::get<double>() && json.is_number())
    return json.get<double>();
  if (type == rttr::type::get<bool>() && json.is_boolean())
    return json.get<bool>();
  if (type == rttr::type::get<std::string>() && json.is_string())
    return json.get<std::string>();

  // 扩充更多写操作的整型支持
  if (type == rttr::type::get<unsigned int>() && json.is_number_unsigned())
    return json.get<unsigned int>();
  if (type == rttr::type::get<long>() && json.is_number_integer())
    return json.get<long>();
  if (type == rttr::type::get<unsigned long>() && json.is_number_unsigned())
    return json.get<unsigned long>();
  if (type == rttr::type::get<long long>() && json.is_number_integer())
    return json.get<long long>();
  if (type == rttr::type::get<unsigned long long>() && json.is_number_unsigned())
    return json.get<unsigned long long>();

  // 处理数组/容器类型
  if (type.is_sequential_container() && json.is_array()) {
    // 创建目标类型的容器实例
    rttr::variant container_var = type.create();
    if (!container_var.is_valid()) {
      std::cerr << "Failed to create container for type: " << type.get_name().to_string() << std::endl;
      return rttr::variant();
    }

    // 创建顺序容器视图以便操作
    auto view = container_var.create_sequential_view();
    if (!view.is_valid()) {
      std::cerr << "Failed to create sequential view for type: " << type.get_name().to_string() << std::endl;
      return rttr::variant();
    }

    // 获取容器元素类型
    rttr::type element_type = view.get_value_type();

    // 遍历JSON数组，转换每个元素并添加到容器
    for (const auto& json_item : json) {
      rttr::variant element_var = json_to_variant(json_item, element_type);
      if (element_var.is_valid()) {
        view.insert(view.end(), element_var);
      } else {
        std::cerr << "Failed to convert array element to type: " << element_type.get_name().to_string() << std::endl;
        return rttr::variant();
      }
    }

    return container_var;
  }

  // 【新增】处理类对象（如Vec2d）的反序列化
  if (type.is_class() && json.is_object()) {
    std::cerr << "[json_to_variant] Creating class instance for type: " << type.get_name().to_string() << std::endl;
    
    // 创建类对象实例
    rttr::variant obj_var = type.create();
    if (!obj_var.is_valid()) {
      std::cerr << "[json_to_variant] FAILED to create class instance for type: " << type.get_name().to_string() << std::endl;
      std::cerr << "[json_to_variant] Type has constructor? Check RTTR registration with .constructor<...>()" << std::endl;
      return rttr::variant();
    }
    
    std::cerr << "[json_to_variant] Class instance created successfully" << std::endl;

    // 创建instance以便设置属性
    rttr::instance inst(obj_var);

    // 遍历JSON对象的属性，设置类对象的属性值
    for (auto it = json.begin(); it != json.end(); ++it) {
      rttr::property prop = type.get_property(it.key());
      if (prop.is_valid()) {
        rttr::variant prop_var = json_to_variant(it.value(), prop.get_type());
        if (prop_var.is_valid()) {
          prop.set_value(inst, prop_var);
          std::cerr << "[json_to_variant] Set property '" << it.key() << "' = " << it.value() << std::endl;
        } else {
          std::cerr << "[json_to_variant] Failed to convert property '" << it.key() << "' for type: " << type.get_name().to_string() << std::endl;
        }
      } else {
        std::cerr << "[json_to_variant] Property '" << it.key() << "' not found in type: " << type.get_name().to_string() << std::endl;
      }
    }

    return obj_var;
  }

  std::cerr << "[json_to_variant] No handler for type: " << type.get_name().to_string() << ", json type: " << json.type_name() << std::endl;
  return rttr::variant();
}

}  // namespace agent