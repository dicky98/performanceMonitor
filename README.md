# 系统资源监控程序 (Performance Monitor)

一个基于C++的跨平台系统资源监控工具，能够实时监控CPU、内存、GPU和显存使用情况，并在资源使用率超过阈值时记录详细信息。

## 功能特性

- **实时监控**: 每秒检查一次系统资源使用情况
- **多资源监控**: 支持CPU、内存、GPU、显存监控
- **智能告警**: 资源使用率超过阈值时自动记录
- **进程追踪**: 记录占用资源最高的前5个进程信息
- **灵活配置**: 支持配置文件和命令行参数
- **双重日志**: 同时输出到文件和控制台

## 监控指标

### CPU监控
- 整体CPU使用率
- 各核心CPU使用率
- 默认阈值: 80%

### 内存监控
- 已用内存/总内存
- 内存使用百分比
- 默认阈值: 85%

### GPU监控
- GPU使用率（支持NVIDIA显卡）
- 默认阈值: 80%

### 显存监控
- 已用显存/总显存
- 显存使用百分比
- 默认阈值: 85%

## 系统要求

- Linux系统（Ubuntu 18.04+推荐）
- GCC 7.0+ 或 Clang 6.0+
- CMake 3.16+
- NVIDIA驱动（GPU监控功能）

## 快速开始

### 1. 编译项目
```bash
# 创建构建目录
mkdir build && cd build

# 配置和编译
cmake ..
make

# 运行程序
./PerformanceMonitor --help
```

### 2. 基本使用
```bash
# 使用默认配置运行
./PerformanceMonitor

# 设置自定义阈值
./PerformanceMonitor --threshold cpu=90 --threshold memory=95

# 详细输出模式
./PerformanceMonitor --verbose

# 指定配置文件
./PerformanceMonitor --config ../config/monitor.conf
```

### 3. 测试功能
```bash
# 运行单元测试
cd tests && ./test_basic

# 运行演示程序
cd .. && ./demo
```

## 编译安装

### 系统要求
- Linux系统 (Ubuntu 18.04+推荐)
- GCC 7.0+ 或 Clang 6.0+
- CMake 3.16+
- NVIDIA驱动 (GPU监控功能，可选)

### 完整安装
```bash
# 克隆项目
git clone <repository-url>
cd performanceMonitor

# 编译
mkdir build && cd build
cmake ..
make

# 安装 (可选)
sudo make install
```

## 使用方法

### 基本使用
```bash
./PerformanceMonitor
```

### 命令行参数
```bash
./PerformanceMonitor [选项]

选项:
  -c, --config <file>     指定配置文件路径
  -t, --threshold <type>=<value>  设置阈值 (cpu=80, memory=85, gpu=80, vram=85)
  -l, --log-file <file>   指定日志文件路径
  -v, --verbose           详细输出模式
  -h, --help              显示帮助信息
```

### 配置文件示例
```ini
# monitor.conf
[thresholds]
cpu=80
memory=85
gpu=80
vram=85

[logging]
log_file=logs/monitor.log
console_output=true
log_level=info

[monitoring]
interval=1000  # 监控间隔(毫秒)
```

## 输出示例

```
[2024-01-15 10:30:15] INFO: 系统资源监控启动
[2024-01-15 10:30:16] WARNING: CPU使用率超过阈值: 85.2%
  占用最高的进程:
  1. firefox (PID: 1234) - CPU: 45.2%
  2. chrome (PID: 5678) - CPU: 25.1%
  3. code (PID: 9012) - CPU: 15.3%
  4. systemd (PID: 1) - CPU: 2.1%
  5. kworker (PID: 123) - CPU: 1.8%
```

## 项目结构

```
performanceMonitor/
├── CMakeLists.txt          # CMake配置文件
├── README.md               # 项目说明
├── config/
│   └── monitor.conf        # 默认配置文件
├── include/                # 头文件目录
│   ├── Common.h
│   ├── Config.h
│   ├── Logger.h
│   ├── ProcessInfo.h
│   └── ResourceMonitor.h
├── src/                    # 源文件目录
│   ├── main.cpp
│   ├── Config.cpp
│   ├── Logger.cpp
│   ├── ProcessInfo.cpp
│   └── ResourceMonitor.cpp
├── tests/                  # 测试目录
└── logs/                   # 日志目录
```

## 开发状态

- [x] 基础项目结构
- [x] CPU监控实现 (整体和各核心)
- [x] 内存监控实现
- [x] GPU监控实现 (NVIDIA显卡支持)
- [x] 显存监控实现
- [x] 进程信息获取 (CPU和内存占用排序)
- [x] 日志系统 (文件和控制台输出)
- [x] 配置管理 (配置文件和命令行参数)
- [x] 告警系统 (阈值检测和冷却机制)
- [x] 单元测试框架
- [x] CMake构建系统
- [x] 完整的项目文档

## 已实现功能

### 核心监控功能
- ✅ CPU使用率监控 (总体 + 各核心)
- ✅ 内存使用率监控 (已用/总量/百分比)
- ✅ GPU使用率监控 (NVIDIA显卡)
- ✅ 显存使用率监控 (已用/总量/百分比)
- ✅ 实时进程信息收集
- ✅ 资源占用排序 (CPU/内存)

### 告警系统
- ✅ 可配置阈值检测
- ✅ 告警冷却机制
- ✅ 详细告警日志
- ✅ 占用最高进程追踪

### 配置管理
- ✅ 配置文件支持 (INI格式)
- ✅ 命令行参数解析
- ✅ 默认配置生成
- ✅ 配置验证

### 日志系统
- ✅ 多级别日志 (DEBUG/INFO/WARNING/ERROR)
- ✅ 文件和控制台双输出
- ✅ 日志轮转 (大小和数量限制)
- ✅ 时间戳和格式化

### 构建和测试
- ✅ CMake构建系统
- ✅ 跨平台兼容性 (Linux优先)
- ✅ 单元测试框架
- ✅ 演示程序

## 故障排除

### 编译问题

**问题**: `fatal error: filesystem: No such file or directory`
```bash
# 解决方案: 使用较新的编译器或添加链接库
g++ -std=c++17 -lstdc++fs ...
```

**问题**: `undefined reference to pthread_create`
```bash
# 解决方案: 添加pthread链接
g++ -pthread ...
```

### 运行时问题

**问题**: GPU监控不工作
```bash
# 检查NVIDIA驱动和nvidia-smi
nvidia-smi
which nvidia-smi

# 禁用GPU监控
./PerformanceMonitor --config config/monitor.conf
# 在配置文件中设置 enable_gpu=false
```

**问题**: 权限不足
```bash
# 某些系统信息需要特殊权限
sudo ./PerformanceMonitor
```

**问题**: 日志文件无法创建
```bash
# 确保日志目录存在且有写权限
mkdir -p logs
chmod 755 logs
```

### 性能优化

- 增加监控间隔以减少CPU占用
- 禁用不需要的监控功能 (如GPU)
- 调整日志级别以减少I/O

## 许可证

MIT License

## 贡献

欢迎提交Issue和Pull Request！

### 开发指南
1. Fork项目
2. 创建功能分支
3. 提交更改
4. 运行测试
5. 创建Pull Request

### 代码规范
- 使用C++17标准
- 遵循Google C++代码规范
- 添加适当的注释和文档
- 确保所有测试通过
