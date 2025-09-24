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

## 编译安装

### 克隆项目
```bash
git clone <repository-url>
cd performanceMonitor
```

### 编译
```bash
mkdir build
cd build
cmake ..
make
```

### 安装
```bash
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

## 开发计划

- [x] 基础项目结构
- [ ] CPU监控实现
- [ ] 内存监控实现
- [ ] GPU监控实现
- [ ] 进程信息获取
- [ ] 日志系统
- [ ] 配置管理
- [ ] 单元测试

## 许可证

MIT License

## 贡献

欢迎提交Issue和Pull Request！
