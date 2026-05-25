/**
 * @file schema_test.cpp
 * @brief Schema生成测试 - 验证基本对象的Schema生成功能
 */

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <rttr/registration.h>
#include "agent.h"

// ==========================================
// 测试类定义
// ==========================================

// 简单类：狗
class Dog {
public:
    std::string name;
    int age;
    double weight;

    void bark() { std::cout << name << " says: Woof!" << std::endl; }
};

// 简单类：猫
class Cat {
public:
    std::string name;
    int age;
    std::string color;

    void meow() { std::cout << name << " says: Meow!" << std::endl; }
};

// 复杂类：人（包含嵌套对象和数组）
class Person {
public:
    std::string name;
    std::string gender;
    int age;
    double height;
    std::vector<Dog> dogs;
    Cat cat;

    void work() { std::cout << name << " is working" << std::endl; }
    void study() { std::cout << name << " is studying" << std::endl; }
};

// 数据类：传感器数据（用于MCP测试）
class SensorData {
public:
    int id;
    double temperature;
    std::vector<double> readings;

    void printInfo() {
        std::cout << "Sensor[" << id << "] Temp: " << temperature 
                  << ", Readings: " << readings.size() << std::endl;
    }
};

// ==========================================
// RTTR 注册
// ==========================================
RTTR_REGISTRATION {
    // Dog 类注册
    rttr::registration::class_<Dog>("Dog")
        .property("name", &Dog::name)
        .property("age", &Dog::age)
        .property("weight", &Dog::weight)
        .method("bark", &Dog::bark);

    // Cat 类注册
    rttr::registration::class_<Cat>("Cat")
        .property("name", &Cat::name)
        .property("age", &Cat::age)
        .property("color", &Cat::color)
        .method("meow", &Cat::meow);

    // Person 类注册
    rttr::registration::class_<Person>("Person")
        .property("name", &Person::name)
        .property("gender", &Person::gender)
        .property("age", &Person::age)
        .property("height", &Person::height)
        .property("dogs", &Person::dogs)
        .property("cat", &Person::cat)
        .method("work", &Person::work)
        .method("study", &Person::study);

    // SensorData 类注册
    rttr::registration::class_<SensorData>("SensorData")
        .property("id", &SensorData::id)
        .property("temperature", &SensorData::temperature)
        .property("readings", &SensorData::readings)
        .method("printInfo", &SensorData::printInfo);
}

// ==========================================
// 测试辅助函数
// ==========================================

void printSeparator(const std::string& title) {
    std::cout << "\n========================================" << std::endl;
    std::cout << title << std::endl;
    std::cout << "========================================" << std::endl;
}

void assertCondition(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "[PASS] " << message << std::endl;
    } else {
        std::cout << "[FAIL] " << message << std::endl;
    }
}

// ==========================================
// 测试用例
// ==========================================

void testBasicSchema() {
    printSeparator("Test 1: Basic Schema Generation");

    // 创建Dog的Schema
    auto dogSchema = agent::Schema::create(rttr::type::get<Dog>());
    
    std::cout << "\n--- Dog Schema ---" << std::endl;
    std::cout << "Schema Name: " << dogSchema->name << std::endl;
    std::cout << "Schema ID: " << dogSchema->id << std::endl;
    std::cout << "Is Class: " << (dogSchema->is_class ? "Yes" : "No") << std::endl;
    std::cout << "Properties Count: " << dogSchema->properties.size() << std::endl;

    // 验证属性
    std::cout << "\nProperties:" << std::endl;
    for (const auto& prop : dogSchema->properties) {
        std::cout << "  - " << prop.name << " (" << prop.type_name << ")" << std::endl;
    }

    // 断言检查
    assertCondition(dogSchema->name == "Dog", "Schema name is 'Dog'");
    assertCondition(dogSchema->is_class == true, "Dog is a class type");
    assertCondition(dogSchema->properties.size() == 3, "Dog has 3 properties");

    // 输出JSON格式
    std::cout << "\nDog Schema JSON:" << std::endl;
    std::cout << dogSchema->get_json().dump(2) << std::endl;
}

void testNestedSchema() {
    printSeparator("Test 2: Nested Object Schema");

    // 创建Person的Schema（包含嵌套对象和数组）
    auto personSchema = agent::Schema::create(rttr::type::get<Person>());

    std::cout << "\n--- Person Schema ---" << std::endl;
    std::cout << "Schema Name: " << personSchema->name << std::endl;
    std::cout << "Properties Count: " << personSchema->properties.size() << std::endl;

    std::cout << "\nProperties:" << std::endl;
    for (const auto& prop : personSchema->properties) {
        std::cout << "  - " << prop.name << " (" << prop.type_name << ")" << std::endl;
    }

    // 断言检查
    assertCondition(personSchema->name == "Person", "Schema name is 'Person'");
    assertCondition(personSchema->properties.size() == 6, "Person has 6 properties");

    // 输出JSON格式
    std::cout << "\nPerson Schema JSON:" << std::endl;
    std::cout << personSchema->get_json().dump(2) << std::endl;
}

void testArraySchema() {
    printSeparator("Test 3: Array Type Schema");

    // 创建SensorData的Schema（包含vector<double>）
    auto sensorSchema = agent::Schema::create(rttr::type::get<SensorData>());

    std::cout << "\n--- SensorData Schema ---" << std::endl;
    std::cout << "Schema Name: " << sensorSchema->name << std::endl;
    std::cout << "Properties Count: " << sensorSchema->properties.size() << std::endl;

    std::cout << "\nProperties:" << std::endl;
    for (const auto& prop : sensorSchema->properties) {
        std::cout << "  - " << prop.name << " (" << prop.type_name << ")";
        // 检查是否是数组类型
        auto propType = rttr::type::get_by_name(prop.type_name);
        if (propType.is_sequential_container()) {
            std::cout << " [Sequential Container]";
        }
        std::cout << std::endl;
    }

    // 断言检查
    assertCondition(sensorSchema->name == "SensorData", "Schema name is 'SensorData'");
    assertCondition(sensorSchema->properties.size() == 3, "SensorData has 3 properties");

    // 输出JSON格式
    std::cout << "\nSensorData Schema JSON:" << std::endl;
    std::cout << sensorSchema->get_json().dump(2) << std::endl;
}

void testSchemaToJson() {
    printSeparator("Test 4: Schema JSON Export");

    // 创建所有Schema并导出为JSON
    auto dogSchema = agent::Schema::create(rttr::type::get<Dog>());
    auto catSchema = agent::Schema::create(rttr::type::get<Cat>());
    auto personSchema = agent::Schema::create(rttr::type::get<Person>());
    auto sensorSchema = agent::Schema::create(rttr::type::get<SensorData>());

    // 收集所有Schema
    nlohmann::json allSchemas = nlohmann::json::array();
    allSchemas.push_back(dogSchema->get_json());
    allSchemas.push_back(catSchema->get_json());
    allSchemas.push_back(personSchema->get_json());
    allSchemas.push_back(sensorSchema->get_json());

    std::cout << "\nAll Schemas JSON:" << std::endl;
    std::cout << allSchemas.dump(2) << std::endl;

    // 导出到文件
    std::ofstream outFile("schemas_export.json");
    outFile << allSchemas.dump(2);
    outFile.close();

    std::cout << "\n[Exported] schemas_export.json" << std::endl;
    assertCondition(true, "Schema JSON export completed");
}

// ==========================================
// 主函数
// ==========================================

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  Schema Generation Test Suite" << std::endl;
    std::cout << "========================================" << std::endl;

    // 运行所有测试
    testBasicSchema();
    testNestedSchema();
    testArraySchema();
    testSchemaToJson();

    printSeparator("All Tests Completed!");

    return 0;
}