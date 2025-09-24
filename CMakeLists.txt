cmake_minimum_required(VERSION 3.16)
project(PerformanceMonitor VERSION 1.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# 查找必要的包
find_package(Threads REQUIRED)

# 检查C++17文件系统支持
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
#include <filesystem>
int main() { std::filesystem::path p; return 0; }
" HAS_FILESYSTEM)

if(NOT HAS_FILESYSTEM)
    # 对于较老的编译器，可能需要链接stdc++fs
    set(FILESYSTEM_LIB stdc++fs)
endif()

# 包含目录
include_directories(include)

# 源文件
set(SOURCES
    src/main.cpp
    src/ResourceMonitor.cpp
    src/ProcessInfo.cpp
    src/Logger.cpp
    src/Config.cpp
)

# 头文件
set(HEADERS
    include/ResourceMonitor.h
    include/ProcessInfo.h
    include/Logger.h
    include/Config.h
    include/Common.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接库
target_link_libraries(${PROJECT_NAME}
    Threads::Threads
    ${FILESYSTEM_LIB}
)

# 安装规则
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# 配置文件安装
install(FILES config/monitor.conf
    DESTINATION etc/${PROJECT_NAME}
)

# 创建目录
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/logs)

# 测试选项
option(BUILD_TESTS "Build tests" ON)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
