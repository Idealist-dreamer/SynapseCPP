cmake_minimum_required(VERSION 3.24)

# ========================================
# 输出目录配置
# ========================================
set(OUTPUT_BASE_DIR "${RUNTIME_ARCHIVE_LIBRARY_BASE_DIRECTORY}")

# ========================================
# 1. Schema生成测试
# ========================================
add_executable(schema_test schema_test.cpp)

set_target_properties(schema_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Bin"
    ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
    LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
)

target_link_libraries(schema_test 
    PRIVATE 
        agent::cpp
        RTTR::Core
        nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(schema_test PRIVATE /W4 /MP /utf-8)
endif()

# ========================================
# 2. 对象序列化/反序列化测试
# ========================================
add_executable(object_test object_test.cpp)

set_target_properties(object_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Bin"
    ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
    LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
)

target_link_libraries(object_test 
    PRIVATE 
        agent::cpp
        RTTR::Core
        nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(object_test PRIVATE /W4 /MP /utf-8)
endif()

# ========================================
# 3. MCP服务器测试
# ========================================
add_executable(mcp_test mcp_test.cpp)

set_target_properties(mcp_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Bin"
    ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
    LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
)

# 添加 cpp-mcp 头文件路径
target_include_directories(mcp_test 
    PRIVATE 
        ${CMAKE_SOURCE_DIR}/external/cpp-mcp/include
        ${CMAKE_SOURCE_DIR}/external/cpp-mcp/common
)

target_link_libraries(mcp_test 
    PRIVATE 
        agent::cpp
        mcp
        RTTR::Core
        nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(mcp_test PRIVATE /W4 /MP /utf-8)
endif()

# 如果启用了 SSL，链接 OpenSSL
if(MCP_SSL)
    target_link_libraries(mcp_test PRIVATE ${OPENSSL_LIBRARIES})
endif()

# ========================================
# 添加测试（可选，如果使用 CTest）
# ========================================
if(BUILD_TESTING)
    enable_testing()
    add_test(NAME SchemaTest COMMAND schema_test)
    add_test(NAME ObjectTest COMMAND object_test)
    # MCP测试需要手动运行，不添加到CTest
endif()