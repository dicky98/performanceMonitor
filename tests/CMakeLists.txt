# 测试CMakeLists.txt

# 创建测试可执行文件
add_executable(test_basic test_basic.cpp
    ../src/ResourceMonitor.cpp
    ../src/ProcessInfo.cpp
    ../src/Logger.cpp
    ../src/Config.cpp
)

# 包含目录
target_include_directories(test_basic PRIVATE ../include)

# 链接库
target_link_libraries(test_basic 
    Threads::Threads
    ${FILESYSTEM_LIB}
)

# 添加测试
add_test(NAME BasicTest COMMAND test_basic)
