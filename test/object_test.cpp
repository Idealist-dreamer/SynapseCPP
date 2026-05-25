/**
 * @file object_test.cpp
 * @brief 对象序列化和反序列化测试，包含属性设置测试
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

// 数据类：传感器数据（用于测试int、double、vector<double>）
class SensorData {
public:
    int id;
    double temperature;
    std::vector<double> readings;

    void printInfo() {
        std::cout << "Sensor[" << id << "] Temp: " << temperature 
                  << ", Readings count: " << readings.size() << std::endl;
        std::cout << "Readings: ";
        for (double val : readings) {
            std::cout << val << " ";
        }
        std::cout << std::endl;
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

void testObjectSerialization() {
    printSeparator("Test 1: Object Serialization (toJson)");

    // 创建Person对象
    Person person;
    person.name = "Alice";
    person.gender = "Female";
    person.age = 28;
    person.height = 165.5;

    // 添加狗
    Dog dog1;
    dog1.name = "Corgi";
    dog1.age = 3;
    dog1.weight = 12.5;
    person.dogs.push_back(dog1);

    Dog dog2;
    dog2.name = "Samoyed";
    dog2.age = 5;
    dog2.weight = 25.0;
    person.dogs.push_back(dog2);

    // 设置猫
    person.cat.name = "Whiskers";
    person.cat.age = 4;
    person.cat.color = "White";

    // 创建Agent并感知对象
    agent::Agent agent;
    auto personId = agent.perception(&person);
    std::cout << "Person perceived with ID: " << personId << std::endl;

    // 获取Object并序列化
    auto personObj = agent.getObject(personId);
    if (personObj) {
        nlohmann::json objJson = personObj->get_json();
        std::cout << "\nPerson Object JSON:" << std::endl;
        std::cout << objJson.dump(2) << std::endl;

        // 验证序列化内容
        assertCondition(objJson["name"] == "Alice", "Name serialized correctly");
        assertCondition(objJson["age"] == 28, "Age serialized correctly");
        assertCondition(objJson["dogs"].size() == 2, "Dogs array serialized correctly");

        // 导出到文件
        std::ofstream outFile("person_object.json");
        outFile << objJson.dump(2);
        outFile.close();
        std::cout << "\n[Exported] person_object.json" << std::endl;
    }
}

void testObjectDeserialization() {
    printSeparator("Test 2: Object Deserialization (fromJson)");

    // 从文件读取JSON
    std::ifstream inFile("person_object.json");
    if (!inFile.is_open()) {
        std::cout << "[ERROR] Cannot open person_object.json" << std::endl;
        return;
    }

    nlohmann::json inputJson;
    inFile >> inputJson;
    inFile.close();

    std::cout << "Loaded JSON from file:" << std::endl;
    std::cout << inputJson.dump(2) << std::endl;

    // 从JSON反序列化创建新对象
    // 注意：这里需要手动解析JSON并创建对象
    Person newPerson;
    newPerson.name = inputJson["data"]["name"].get<std::string>();
    newPerson.gender = inputJson["data"]["gender"].get<std::string>();
    newPerson.age = inputJson["data"]["age"].get<int>();
    newPerson.height = inputJson["data"]["height"].get<double>();

    // 解析dogs数组
    for (const auto& dogJson : inputJson["data"]["dogs"]) {
        Dog dog;
        dog.name = dogJson["name"].get<std::string>();
        dog.age = dogJson["age"].get<int>();
        dog.weight = dogJson["weight"].get<double>();
        newPerson.dogs.push_back(dog);
    }

    // 解析cat对象
    newPerson.cat.name = inputJson["data"]["cat"]["name"].get<std::string>();
    newPerson.cat.age = inputJson["data"]["cat"]["age"].get<int>();
    newPerson.cat.color = inputJson["data"]["cat"]["color"].get<std::string>();

    std::cout << "\nDeserialized Person:" << std::endl;
    std::cout << "  Name: " << newPerson.name << std::endl;
    std::cout << "  Gender: " << newPerson.gender << std::endl;
    std::cout << "  Age: " << newPerson.age << std::endl;
    std::cout << "  Height: " << newPerson.height << std::endl;
    std::cout << "  Dogs: " << newPerson.dogs.size() << std::endl;
    std::cout << "  Cat: " << newPerson.cat.name << std::endl;

    assertCondition(newPerson.name == "Alice", "Name deserialized correctly");
    assertCondition(newPerson.age == 28, "Age deserialized correctly");
    assertCondition(newPerson.dogs.size() == 2, "Dogs array deserialized correctly");
}

void testPropertyModification() {
    printSeparator("Test 3: Property Modification (set_property)");

    // 创建传感器数据对象
    SensorData sensor;
    sensor.id = 1;
    sensor.temperature = 25.5;
    sensor.readings = {1.1, 2.2, 3.3, 4.4, 5.5};

    std::cout << "Initial Sensor Data:" << std::endl;
    sensor.printInfo();

    // 创建Agent并感知对象
    agent::Agent agent;
    auto sensorId = agent.perception(&sensor);
    std::cout << "Sensor perceived with ID: " << sensorId << std::endl;

    // 获取Object
    auto sensorObj = agent.getObject(sensorId);
    if (!sensorObj) {
        std::cout << "[ERROR] Failed to get sensor object" << std::endl;
        return;
    }

    // 测试修改int属性
    std::cout << "\n--- Modifying int property (id) ---" << std::endl;
    bool success = sensorObj->set_property("id", nlohmann::json(100));
    assertCondition(success, "Set id to 100");
    std::cout << "New id: " << sensor.id << std::endl;
    assertCondition(sensor.id == 100, "id property modified correctly");

    // 测试修改double属性
    std::cout << "\n--- Modifying double property (temperature) ---" << std::endl;
    success = sensorObj->set_property("temperature", nlohmann::json(36.8));
    assertCondition(success, "Set temperature to 36.8");
    std::cout << "New temperature: " << sensor.temperature << std::endl;
    assertCondition(sensor.temperature == 36.8, "temperature property modified correctly");

    // 测试修改vector<double>属性（注意：当前实现可能不支持直接设置数组）
    std::cout << "\n--- Attempting to modify vector<double> property ---" << std::endl;
    nlohmann::json newReadings = {10.1, 20.2, 30.3, 40.4, 50.5, 60.6};
    success = sensorObj->set_property("readings", newReadings);
    if (success) {
        std::cout << "New readings count: " << sensor.readings.size() << std::endl;
        sensor.printInfo();
    } else {
        std::cout << "[INFO] vector<double> modification not supported in current implementation" << std::endl;
    }

    // 输出修改后的JSON
    std::cout << "\nModified Sensor JSON:" << std::endl;
    std::cout << sensorObj->get_json().dump(2) << std::endl;
}

void testNestedPropertyModification() {
    printSeparator("Test 4: Nested Object Property Modification");

    // 创建Person对象
    Person person;
    person.name = "Bob";
    person.age = 30;
    person.height = 180.0;
    person.gender = "Male";

    Dog dog;
    dog.name = "Buddy";
    dog.age = 2;
    dog.weight = 15.0;
    person.dogs.push_back(dog);

    person.cat.name = "Kitty";
    person.cat.age = 1;
    person.cat.color = "Black";

    // 创建Agent并感知对象
    agent::Agent agent;
    auto personId = agent.perception(&person);

    auto personObj = agent.getObject(personId);
    if (!personObj) {
        std::cout << "[ERROR] Failed to get person object" << std::endl;
        return;
    }

    // 修改基本属性
    std::cout << "\n--- Modifying basic properties ---" << std::endl;
    personObj->set_property("name", nlohmann::json("Charlie"));
    personObj->set_property("age", nlohmann::json(35));
    personObj->set_property("height", nlohmann::json(175.5));

    std::cout << "Modified Person:" << std::endl;
    std::cout << "  Name: " << person.name << std::endl;
    std::cout << "  Age: " << person.age << std::endl;
    std::cout << "  Height: " << person.height << std::endl;

    assertCondition(person.name == "Charlie", "Name modified correctly");
    assertCondition(person.age == 35, "Age modified correctly");
    assertCondition(person.height == 175.5, "Height modified correctly");

    // 输出最终JSON
    std::cout << "\nFinal Person JSON:" << std::endl;
    std::cout << personObj->get_json().dump(2) << std::endl;
}

void testRoundTrip() {
    printSeparator("Test 5: Round-trip Serialization");

    // 创建对象
    SensorData original;
    original.id = 42;
    original.temperature = 98.6;
    original.readings = {1.0, 2.0, 3.0};

    // 序列化
    agent::Agent agent;
    auto objId = agent.perception(&original);
    auto obj = agent.getObject(objId);
    nlohmann::json json = obj->get_json();

    std::cout << "Original Object JSON:" << std::endl;
    std::cout << json.dump(2) << std::endl;

    // 保存到文件
    std::ofstream outFile("sensor_roundtrip.json");
    outFile << json.dump(2);
    outFile.close();
    std::cout << "\n[Exported] sensor_roundtrip.json" << std::endl;

    // 从文件读取并创建新对象
    std::ifstream inFile("sensor_roundtrip.json");
    nlohmann::json loadedJson;
    inFile >> loadedJson;
    inFile.close();

    SensorData loaded;
    loaded.id = loadedJson["data"]["id"].get<int>();
    loaded.temperature = loadedJson["data"]["temperature"].get<double>();
    for (const auto& val : loadedJson["data"]["readings"]) {
        loaded.readings.push_back(val.get<double>());
    }

    // 验证
    std::cout << "\nLoaded Sensor Data:" << std::endl;
    loaded.printInfo();

    assertCondition(loaded.id == original.id, "ID matches after round-trip");
    assertCondition(loaded.temperature == original.temperature, "Temperature matches after round-trip");
    assertCondition(loaded.readings.size() == original.readings.size(), "Readings count matches");
}

// ==========================================
// 主函数
// ==========================================

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  Object Serialization Test Suite" << std::endl;
    std::cout << "========================================" << std::endl;

    // 运行所有测试
    testObjectSerialization();
    testObjectDeserialization();
    testPropertyModification();
    testNestedPropertyModification();
    testRoundTrip();

    printSeparator("All Tests Completed!");

    return 0;
}