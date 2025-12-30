cmake_minimum_required(VERSION 3.15)
project(DeviceManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src
)

# 第三方库（使用vcpkg或系统包管理器）
find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)

# 可选：如果使用asio（header-only）
# 可以从 https://github.com/chriskohlhoff/asio 下载

# 源文件
file(GLOB_RECURSE SOURCES
    "src/*.cpp"
    "src/*.h"
)

# 排除测试文件
list(FILTER SOURCES EXCLUDE REGEX ".*test.*")

# 可执行文件
add_executable(device_manager
    ${SOURCES}
    src/main.cpp
)

target_link_libraries(device_manager
    Threads::Threads
    OpenSSL::SSL
    OpenSSL::Crypto
)

# 示例程序
if(EXISTS ${CMAKE_SOURCE_DIR}/examples/example_usage.cpp)
    add_executable(example_usage
        examples/example_usage.cpp
        ${SOURCES}
    )
    target_link_libraries(example_usage
        Threads::Threads
        OpenSSL::SSL
        OpenSSL::Crypto
    )
endif()

# 测试程序
if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_device_manager.cpp)
    add_executable(test_device_manager
        tests/test_device_manager.cpp
        ${SOURCES}
    )
    target_link_libraries(test_device_manager
        Threads::Threads
        OpenSSL::SSL
        OpenSSL::Crypto
    )
endif()

# 完整测试程序
if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_device_manager_complete.cpp)
    add_executable(test_device_manager_complete
        tests/test_device_manager_complete.cpp
        ${SOURCES}
    )
    target_link_libraries(test_device_manager_complete
        Threads::Threads
        OpenSSL::SSL
        OpenSSL::Crypto
    )
endif()

# 多喷头测试程序
if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_multi_printhead.cpp)
    add_executable(test_multi_printhead
        tests/test_multi_printhead.cpp
        ${SOURCES}
    )
    target_link_libraries(test_multi_printhead
        Threads::Threads
        OpenSSL::SSL
        OpenSSL::Crypto
    )
endif()

# 安装规则
install(TARGETS device_manager DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)

