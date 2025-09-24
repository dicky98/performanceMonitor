# 系统资源监控程序 - 项目总结

## 项目概述

本项目是一个基于C++17和CMake的系统资源监控程序，能够实时监控CPU、内存、GPU和显存使用情况，并在资源使用率超过预设阈值时记录详细信息。

## 技术架构

### 核心组件

1. **ResourceMonitor** - 资源监控核心类
   - CPU使用率监控 (整体和各核心)
   - 内存使用率监控
   - GPU/显存监控 (NVIDIA支持)
   - 阈值检测和告警触发

2. **ProcessInfoCollector** - 进程信息收集器
   - 从/proc文件系统读取进程信息
   - CPU和内存使用率计算
   - 进程排序和筛选

3. **Logger** - 日志系统
   - 多级别日志支持
   - 文件和控制台双输出
   - 日志轮转机制

4. **ConfigManager** - 配置管理器
   - INI格式配置文件解析
   - 命令行参数处理
   - 配置验证

### 技术特性

- **C++17标准**: 使用现代C++特性
- **CMake构建**: 跨平台构建支持
- **多线程**: 独立监控线程
- **信号处理**: 优雅的程序退出
- **内存安全**: RAII和智能指针
- **异常安全**: 完整的异常处理

## 功能实现

### 监控功能
- ✅ CPU使用率 (通过/proc/stat)
- ✅ 内存使用率 (通过/proc/meminfo)
- ✅ GPU使用率 (通过nvidia-smi)
- ✅ 显存使用率 (通过nvidia-smi)
- ✅ 进程信息 (通过/proc/[pid]/)

### 告警系统
- ✅ 可配置阈值
- ✅ 告警冷却机制
- ✅ 进程追踪
- ✅ 详细日志记录

### 配置管理
- ✅ 配置文件支持
- ✅ 命令行参数
- ✅ 默认值处理
- ✅ 参数验证

## 项目结构

```
performanceMonitor/
├── CMakeLists.txt          # 主构建配置
├── README.md               # 项目文档
├── PROJECT_SUMMARY.md      # 项目总结
├── config/
│   └── monitor.conf        # 默认配置文件
├── include/                # 头文件
│   ├── Common.h           # 通用定义和工具
│   ├── ResourceMonitor.h  # 资源监控器
│   ├── ProcessInfo.h      # 进程信息收集
│   ├── Logger.h           # 日志系统
│   └── Config.h           # 配置管理
├── src/                   # 源文件
│   ├── main.cpp           # 主程序
│   ├── ResourceMonitor.cpp
│   ├── ProcessInfo.cpp
│   ├── Logger.cpp
│   └── Config.cpp
├── tests/                 # 测试文件
│   ├── CMakeLists.txt
│   └── test_basic.cpp
├── build/                 # 构建目录
└── logs/                  # 日志目录
```

## 编译和使用

### 编译
```bash
mkdir build && cd build
cmake ..
make
```

### 基本使用
```bash
# 显示帮助
./PerformanceMonitor --help

# 使用默认配置
./PerformanceMonitor

# 自定义阈值
./PerformanceMonitor --threshold cpu=90 --threshold memory=95

# 详细模式
./PerformanceMonitor --verbose
```

## 技术亮点

1. **模块化设计**: 清晰的组件分离和接口定义
2. **资源安全**: 使用RAII和智能指针管理资源
3. **线程安全**: 适当的互斥锁保护共享数据
4. **错误处理**: 完整的异常处理和错误恢复
5. **可配置性**: 灵活的配置系统
6. **可扩展性**: 易于添加新的监控指标

## 性能考虑

- 使用缓存减少频繁的文件系统访问
- 合理的监控间隔避免过度CPU占用
- 异步日志写入减少I/O阻塞
- 内存池化减少动态分配开销

## 兼容性

- **操作系统**: Linux (Ubuntu 18.04+)
- **编译器**: GCC 7.0+, Clang 6.0+
- **构建工具**: CMake 3.16+
- **依赖**: pthread, nvidia-smi (可选)

## 未来改进

1. **Windows支持**: 添加Windows平台支持
2. **网络监控**: 添加网络I/O监控
3. **磁盘监控**: 添加磁盘使用率监控
4. **Web界面**: 提供Web管理界面
5. **数据库存储**: 支持历史数据存储
6. **邮件告警**: 实现邮件通知功能
7. **性能优化**: 进一步优化性能和内存使用

## 总结

本项目成功实现了一个功能完整的系统资源监控程序，具有良好的架构设计、完整的功能实现和详细的文档。代码质量高，易于维护和扩展，可以作为系统监控工具的基础框架使用。

项目展示了现代C++开发的最佳实践，包括：
- 面向对象设计
- RAII资源管理
- 异常安全编程
- 多线程编程
- 配置管理
- 日志系统设计
- 单元测试

这是一个完整的、可用的系统监控解决方案。
