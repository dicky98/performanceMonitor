#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include <mutex>
#include <atomic>
#include <map>
#include <algorithm>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

namespace PerformanceMonitor 
{
    // 系统资源类型枚举
    enum class ResourceType 
    {
        CPU,
        MEMORY,
        GPU,
        VRAM
    };

    // 进程信息结构体
    struct ProcessInfo 
    {
        int pid;                    // 进程ID
        std::string name;           // 进程名称
        double cpu_usage;           // CPU使用率
        double memory_usage;        // 内存使用率 (MB)
        double memory_percent;      // 内存使用百分比
        
        ProcessInfo() : pid(0), cpu_usage(0.0), memory_usage(0.0), memory_percent(0.0) {}
        
        ProcessInfo(int p, const std::string& n, double cpu, double mem, double mem_pct)
            : pid(p), name(n), cpu_usage(cpu), memory_usage(mem), memory_percent(mem_pct) {}
    };

    // 系统资源信息结构体
    struct SystemResourceInfo 
    {
        // CPU信息
        double cpu_usage_total;                 // 总CPU使用率
        std::vector<double> cpu_usage_per_core; // 各核心CPU使用率
        
        // 内存信息
        unsigned long memory_total;             // 总内存 (KB)
        unsigned long memory_used;              // 已用内存 (KB)
        double memory_percent;                  // 内存使用百分比
        
        // GPU信息
        bool gpu_available;                     // GPU是否可用
        double gpu_usage;                       // GPU使用率
        
        // 显存信息
        unsigned long vram_total;               // 总显存 (MB)
        unsigned long vram_used;                // 已用显存 (MB)
        double vram_percent;                    // 显存使用百分比
        
        // 时间戳
        std::chrono::system_clock::time_point timestamp;
        
        SystemResourceInfo() 
            : cpu_usage_total(0.0), memory_total(0), memory_used(0), memory_percent(0.0),
              gpu_available(false), gpu_usage(0.0), vram_total(0), vram_used(0), vram_percent(0.0),
              timestamp(std::chrono::system_clock::now()) {}
    };

    // 告警信息结构体
    struct AlertInfo 
    {
        ResourceType resource_type;             // 资源类型
        double threshold;                       // 阈值
        double current_value;                   // 当前值
        std::vector<ProcessInfo> top_processes; // 占用最高的进程
        std::chrono::system_clock::time_point timestamp;
        
        AlertInfo(ResourceType type, double thresh, double current)
            : resource_type(type), threshold(thresh), current_value(current),
              timestamp(std::chrono::system_clock::now()) {}
    };

    // 配置信息结构体
    struct MonitorConfig 
    {
        // 阈值配置
        double cpu_threshold = 80.0;
        double memory_threshold = 85.0;
        double gpu_threshold = 80.0;
        double vram_threshold = 85.0;
        
        // 监控配置
        int monitor_interval_ms = 1000;
        bool enable_gpu = true;
        bool enable_per_core_cpu = true;
        int top_processes_count = 5;
        
        // 日志配置
        std::string log_file = "logs/monitor.log";
        bool console_output = true;
        std::string log_level = "info";
        int max_log_size_mb = 100;
        int max_log_files = 5;
        
        // 告警配置
        bool enable_email = false;
        std::string email_address = "";
        int alert_cooldown_seconds = 60;
    };

    // 工具函数
    namespace Utils 
    {
        // 获取当前时间字符串
        inline std::string getCurrentTimeString() 
        {
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;
            
            std::stringstream ss;
            ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
            ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
            return ss.str();
        }
        
        // 资源类型转字符串
        inline std::string resourceTypeToString(ResourceType type) 
        {
            switch (type) 
            {
                case ResourceType::CPU: return "CPU";
                case ResourceType::MEMORY: return "内存";
                case ResourceType::GPU: return "GPU";
                case ResourceType::VRAM: return "显存";
                default: return "未知";
            }
        }
        
        // 检查文件是否存在
        inline bool fileExists(const std::string& path) 
        {
            struct stat buffer;
            return (stat(path.c_str(), &buffer) == 0);
        }
        
        // 创建目录
        inline bool createDirectory(const std::string& path) 
        {
            return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
        }
        
        // 字符串分割
        inline std::vector<std::string> split(const std::string& str, char delimiter) 
        {
            std::vector<std::string> tokens;
            std::stringstream ss(str);
            std::string token;
            while (std::getline(ss, token, delimiter)) 
            {
                tokens.push_back(token);
            }
            return tokens;
        }
        
        // 去除字符串首尾空白
        inline std::string trim(const std::string& str) 
        {
            size_t start = str.find_first_not_of(" \t\n\r");
            if (start == std::string::npos) return "";
            size_t end = str.find_last_not_of(" \t\n\r");
            return str.substr(start, end - start + 1);
        }
    }
}
