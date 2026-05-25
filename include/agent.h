#pragma once

#include "object.h"
#include "mcp_server.h"
#include "mcp_tool.h"
#include <unordered_map>
#include <mutex>
#include <functional>

namespace agent {

using Id = std::uint64_t;
using ToolHandler = std::function<mcp::json(const mcp::json&, const std::string&)>;

class Agent {
 public:
  Agent() = default;
  ~Agent() { stopMcpServer(); }

  template <typename T>
  Id perception(T* obj) {
    auto object = std::make_shared<Object>();
    object->m_data = rttr::variant(obj);
    object->m_schema = m_reflSystem.registry(rttr::type::get<T>());

    std::lock_guard<std::mutex> lock(m_mutex);
    Id id = ++m_nextId;
    m_objectMap.insert({id, object});
    return id;
  }

  void removePerception(Id id) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_objectMap.erase(id);
  }

  void startMcpServer(int port, const std::string& clientId = "", const std::string& clientSecret = "");
  void stopMcpServer();

  void registerTool(const std::string& name, const std::string& description, const mcp::json& inputSchema, ToolHandler handler);

  std::shared_ptr<Object> getObject(Id id) const;
  bool hasObject(Id id) const;

 private:
  Id m_nextId{0};
  mutable std::mutex m_mutex;
  std::unordered_map<Id, std::shared_ptr<Object>> m_objectMap;
  ReflSystem m_reflSystem;

  std::unique_ptr<mcp::server> m_mcpServer;

  mcp::json handleListObjects(const mcp::json& params, const std::string& sessionId);
  mcp::json handleGetObject(const mcp::json& params, const std::string& sessionId);
  mcp::json handleUpdateObject(const mcp::json& params, const std::string& sessionId);
  mcp::json handlePrintObject(const mcp::json& params, const std::string& sessionId);
};

}  // namespace agent