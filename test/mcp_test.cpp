/**
 * @file mcp_test.cpp
 * @brief MCP服务器测试程序 - 使用agent库验证AI读取和修改对象
 * 
 * 此程序演示如何使用agent库创建MCP服务器，AI可以通过MCP工具：
 * 1. list_objects - 列出所有追踪的对象及其Schema
 * 2. get_object - 读取对象的详细数据
 * 3. set_property - 修改对象的属性
 * 
 * 测试类 SensorData 包含：
 *   - int id
 *   - double temperature  
 *   - std::vector<double> readings
 */

#include "agent.h"

#include <iostream>
#include <string>
#include <memory>
#include <rttr/registration.h>

#if defined(_WIN32)
#include <windows.h>
#endif

// ==========================================
// 【必填】请在此处填写您的配置信息
// ==========================================
struct ServerConfig {
    // 【必填】本地MCP服务器端口
    int serverPort = 8889;
    
    // 【Dify MCP 认证配置】
    std::string clientId = "dify-mcp-client";      // 客户端 ID
    std::string clientSecret = "dify-mcp-secret";  // 客户端密钥
};

// 全局配置实例
static ServerConfig g_config;

// ==========================================
// 测试类定义
// ==========================================

/**
 * @brief 传感器数据类
 * 
 * 包含int、double、vector<double>三种类型，
 * 用于验证AI通过MCP读取和修改对象
 */
class SensorData {
public:
    int id;                             // 传感器ID
    double temperature;                 // 当前温度
    std::vector<double> readings;      // 读数数组

    void printInfo() const {
        std::cout << "\n=== Sensor Data ===" << std::endl;
        std::cout << "ID: " << id << std::endl;
        std::cout << "Temperature: " << temperature << std::endl;
        std::cout << "Readings (" << readings.size() << "): ";
        for (size_t i = 0; i < readings.size() && i < 5; ++i) {
            std::cout << readings[i] << " ";
        }
        if (readings.size() > 5) {
            std::cout << "...";
        }
        std::cout << std::endl;
    }
};

// ==========================================
// RTTR 注册
// ==========================================
RTTR_REGISTRATION {
    rttr::registration::class_<SensorData>("SensorData")
        .property("id", &SensorData::id)
        .property("temperature", &SensorData::temperature)
        .property("readings", &SensorData::readings)
        .method("printInfo", &SensorData::printInfo);
}

// ==========================================
// 命令行参数解析
// ==========================================

static void parseCommandLine(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--port" && i + 1 < argc) {
            g_config.serverPort = std::stoi(argv[++i]);
        } else if (arg == "--client-id" && i + 1 < argc) {
            g_config.clientId = argv[++i];
        } else if (arg == "--client-secret" && i + 1 < argc) {
            g_config.clientSecret = argv[++i];
        } else if (arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --port <num>           Local MCP server port (default: 8889)\n"
                      << "  --client-id <id>       MCP client ID (for Dify auth)\n"
                      << "  --client-secret <key>  MCP client secret (for Dify auth)\n"
                      << "  --help                 Show this help\n";
            exit(0);
        }
    }
}

// ==========================================
// 主函数
// ==========================================

int main(int argc, char* argv[]) {
#if defined(_WIN32)
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    
    // 解析命令行参数
    parseCommandLine(argc, argv);
    
    // 创建传感器数据对象
    SensorData sensor;
    sensor.id = 1;
    sensor.temperature = 25.5;
    sensor.readings = {1.1, 2.2, 3.3, 4.4, 5.5};

    std::cout << "\n========================================" << std::endl;
    std::cout << "  Agent MCP Server Test" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Server Port: " << g_config.serverPort << std::endl;
    std::cout << "Client ID: " << g_config.clientId << std::endl;
    
    // 显示初始数据
    std::cout << "\n--- Initial Sensor Data ---" << std::endl;
    sensor.printInfo();

    // 创建Agent并感知对象
    agent::Agent agent;
    auto sensorId = agent.perception(&sensor);
    std::cout << "\nSensor registered with ID: " << sensorId << std::endl;

    // 显示对象JSON
    auto sensorObj = agent.getObject(sensorId);
    if (sensorObj) {
        std::cout << "\n--- Initial Object JSON ---" << std::endl;
        std::cout << sensorObj->get_json().dump(2) << std::endl;
    }

    // 显示Schema信息
    auto schema = agent::Schema::create(rttr::type::get<SensorData>());
    std::cout << "\n--- SensorData Schema ---" << std::endl;
    std::cout << "Schema Name: " << schema->name << std::endl;
    std::cout << "Properties:" << std::endl;
    for (const auto& prop : schema->properties) {
        std::cout << "  - " << prop.name << " (" << prop.type_name << ")" << std::endl;
    }

    // 启动MCP服务器
    std::cout << "\n========================================" << std::endl;
    std::cout << "Starting MCP Server..." << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "\nAvailable MCP Tools:" << std::endl;
    std::cout << "  1. list_objects - List all tracked objects and schemas" << std::endl;
    std::cout << "  2. get_object    - Read object data by ID" << std::endl;
    std::cout << "  3. set_property  - Modify object property" << std::endl;
    std::cout << "\nAI can use these tools to read and modify sensor data!" << std::endl;
    std::cout << "Press Ctrl+C to stop\n" << std::endl;

    // 启动MCP服务器（阻塞模式）
    agent.startMcpServer(g_config.serverPort, g_config.clientId, g_config.clientSecret);

    return 0;
}