// --- START OF FILE agent.cpp ---
#include "agent.h"
#include <iostream>

namespace agent {

std::shared_ptr<Object> Agent::getObject(Id id) const {
  std::lock_guard<std::mutex> lock(m_mutex);
  auto it = m_objectMap.find(id);
  return (it != m_objectMap.end()) ? it->second : nullptr;
}

bool Agent::hasObject(Id id) const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_objectMap.find(id) != m_objectMap.end();
}

void Agent::registerTool(const std::string& name, const std::string& description, const mcp::json& inputSchema, ToolHandler handler) {
  if (!m_mcpServer) {
    std::cerr << "[Agent] Warning: MCP server not started, tool '" << name << "' not registered." << std::endl;
    return;
  }

  mcp::tool_builder builder(name);
  builder.with_description(description);

  if (inputSchema.contains("properties") && inputSchema["properties"].is_object()) {
    for (auto& [propName, propDef] : inputSchema["properties"].items()) {
      std::string type = propDef.value("type", "string");
      std::string desc = propDef.value("description", "");
      bool required = propDef.value("required", true);

      if (type == "number" || type == "integer") {
        builder.with_number_param(propName, desc, required);
      } else if (type == "boolean") {
        builder.with_boolean_param(propName, desc, required);
      } else if (type == "array") {
        builder.with_array_param(propName, desc, "string", required);
      } else if (type == "object") {
        builder.with_object_param(propName, desc, propDef.value("properties", mcp::json::object()), required);
      } else {
        builder.with_string_param(propName, desc, required);
      }
    }
  }

  m_mcpServer->register_tool(builder.build(), handler);
  std::cout << "[Agent] Custom tool '" << name << "' registered." << std::endl;
}

void Agent::startMcpServer(int port, const std::string& clientId, const std::string& clientSecret) {
  mcp::server::configuration serverConfig;
  serverConfig.host = "0.0.0.0";
  serverConfig.port = port;

  m_mcpServer = std::make_unique<mcp::server>(serverConfig);
  m_mcpServer->set_server_info("EDAAgent", "1.0.0");

  if (!clientId.empty() && !clientSecret.empty()) {
    m_mcpServer->set_auth_handler(
        [clientId, clientSecret](const std::string& cId, const std::string& cSecret) { return cId == clientId && cSecret == clientSecret; });
  }

  m_mcpServer->set_capabilities({{"tools", mcp::json::object()}});

  // 1. 列出对象及结构 Schema
  mcp::tool listTool = mcp::tool_builder("list_objects").with_description("Get a list of all tracked C++ objects and their class Schemas.").build();
  m_mcpServer->register_tool(listTool, [this](const mcp::json& p, const std::string& s) { return handleListObjects(p, s); });

  // 2. 读取对象详细数据
  mcp::tool getTool = mcp::tool_builder("get_object")
                          .with_description("Read the full JSON state of a tracked object.")
                          .with_number_param("objectId", "The ID of the object")
                          .build();
  m_mcpServer->register_tool(getTool, [this](const mcp::json& p, const std::string& s) { return handleGetObject(p, s); });

  // 3. 批量修改对象属性 (更适合大模型思维)
  mcp::tool updateTool =
      mcp::tool_builder("update_object")
          .with_description("Update one or more properties of an object.")
          .with_number_param("objectId", "The ID of the object")
          .with_string_param("propertiesJson", "A JSON object of key-value pairs to update (e.g. {\"temperature\": 100, \"readings\": [1,2,3,4]})")
          .build();
  m_mcpServer->register_tool(updateTool, [this](const mcp::json& p, const std::string& s) { return handleUpdateObject(p, s); });

  // 4. 打印对象信息到服务端
  mcp::tool printTool = mcp::tool_builder("print_object")
                            .with_description("Print the specified object's detailed info to the server console.")
                            .with_number_param("objectId", "The ID of the object")
                            .build();
  m_mcpServer->register_tool(printTool, [this](const mcp::json& p, const std::string& s) { return handlePrintObject(p, s); });

  std::cout << "[Agent] MCP Server starting on port " << port << "..." << std::endl;
  m_mcpServer->start(false);  // 非阻塞启动，允许后续注册工具
}

void Agent::stopMcpServer() {
  if (m_mcpServer) {
    m_mcpServer->stop();
    m_mcpServer.reset();
  }
}

mcp::json Agent::handleListObjects(const mcp::json& /*params*/, const std::string& /*sessionId*/) {
  nlohmann::json response;

  // 收集对象列表
  nlohmann::json objectList = nlohmann::json::array();
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& pair : m_objectMap) {
      objectList.push_back({{"id", pair.first}, {"className", pair.second->m_schema->name}});
    }
  }

  response["trackedObjects"] = objectList;
  // 一次性发送系统涉及的所有结构Schema
  response["systemSchemas"] = m_reflSystem.get_all_schemas_json();

  std::string dumpStr = response.dump();
  std::cout << "[MCP] list_objects requested." << std::endl;
  return {{{"type", "text"}, {"text", dumpStr}}};
}

mcp::json Agent::handleGetObject(const mcp::json& params, const std::string& /*sessionId*/) {
  Id objectId = static_cast<Id>(params["objectId"].get<double>());
  auto obj = getObject(objectId);

  if (!obj) {
    throw mcp::mcp_exception(mcp::error_code::invalid_params, "Object not found.");
  }

  std::cout << "[MCP] get_object requested for ID " << objectId << std::endl;
  return {{{"type", "text"}, {"text", obj->get_json().dump()}}};
}

mcp::json Agent::handleUpdateObject(const mcp::json& params, const std::string& /*sessionId*/) {
  Id objectId = static_cast<Id>(params["objectId"].get<double>());
  std::string propsJsonStr = params["propertiesJson"].get<std::string>();

  auto obj = getObject(objectId);
  if (!obj) {
    throw mcp::mcp_exception(mcp::error_code::invalid_params, "Object not found.");
  }

  nlohmann::json jsonValues;
  try {
    jsonValues = nlohmann::json::parse(propsJsonStr);
  } catch (...) {
    throw mcp::mcp_exception(mcp::error_code::invalid_params, "propertiesJson must be a valid JSON object string.");
  }

  bool success = obj->update_properties(jsonValues);
  if (!success) {
    throw mcp::mcp_exception(mcp::error_code::internal_error, "Failed to update some properties. Check property names and types.");
  }

  std::cout << "[MCP] update_object: obj[" << objectId << "] updated values: " << propsJsonStr << std::endl;
  return {{{"type", "text"}, {"text", "Object updated successfully."}}};
}

mcp::json Agent::handlePrintObject(const mcp::json& params, const std::string& /*sessionId*/) {
  Id objectId = static_cast<Id>(params["objectId"].get<double>());
  auto obj = getObject(objectId);

  if (!obj) {
    throw mcp::mcp_exception(mcp::error_code::invalid_params, "Object not found.");
  }

  std::cout << "\n========================================" << std::endl;
  std::cout << ">>> AI Requested Print for Object ID " << objectId << " <<<" << std::endl;

  // 尝试通过反射直接调用对象的 printInfo() 方法
  rttr::instance inst(obj->m_data);
  rttr::type type = inst.get_derived_type();
  rttr::method print_meth = type.get_method("printInfo");

  if (print_meth.is_valid()) {
    print_meth.invoke(inst);
  } else {
    // 如果没有 printInfo 方法，则降级打印 JSON
    std::cout << obj->get_json().dump(2) << std::endl;
  }
  std::cout << "========================================\n" << std::endl;

  return {{{"type", "text"}, {"text", "Successfully printed object info to the server terminal."}}};
}

}  // namespace agent