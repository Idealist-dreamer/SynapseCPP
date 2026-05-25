cmake_minimum_required(VERSION 3.24)
project(agent.cpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(rttr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

set(MCP_BUILD_TESTS OFF CACHE BOOL "Disable MCP tests" FORCE)
add_subdirectory(external/cpp-mcp)

add_library(agent STATIC)
add_library(agent::cpp ALIAS agent)

set(OUTPUT_BASE_DIR "${RUNTIME_ARCHIVE_LIBRARY_BASE_DIRECTORY}")
set_target_properties(agent PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Bin"
    ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
    LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_BASE_DIR}/${PROJECT_NAME}/Lib"
)

target_include_directories(agent PUBLIC include)
target_link_libraries(agent PUBLIC RTTR::Core nlohmann_json::nlohmann_json mcp)

target_sources(agent 
    PRIVATE 
        src/agent.cpp
        src/object.cpp
        src/schema.cpp
        src/reflection.cpp
)

if(MSVC)
    target_compile_options(agent PRIVATE /W4 /MP /utf-8)
endif()

# 添加测试目录
add_subdirectory(test)