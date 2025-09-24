#include "include/Common.h"
#include "include/ResourceMonitor.h"
#include "include/ProcessInfo.h"
#include "include/Logger.h"
#include "include/Config.h"
#include <iostream>

using namespace PerformanceMonitor;

int main() 
{
    try 
    {
        std::cout << "=== 系统资源监控演示程序 ===" << std::endl;
        
        // 初始化日志系统
        Logger& logger = Logger::getInstance();
        logger.initialize("demo.log", true, LogLevel::INFO);
        
        std::cout << "\n1. 测试系统资源信息获取..." << std::endl;
        
        // 创建资源监控器
        ResourceMonitor monitor;
        MonitorConfig config;
        config.enable_gpu = false;  // 禁用GPU以避免依赖问题
        monitor.setConfig(config);
        
        // 获取系统资源信息
        SystemResourceInfo info = monitor.getCurrentResourceInfo();
        
        std::cout << "CPU使用率: " << std::fixed << std::setprecision(1) 
                  << info.cpu_usage_total << "%" << std::endl;
        std::cout << "内存使用率: " << std::fixed << std::setprecision(1) 
                  << info.memory_percent << "%" << std::endl;
        std::cout << "内存使用: " << (info.memory_used / 1024) << "MB / " 
                  << (info.memory_total / 1024) << "MB" << std::endl;
        
        if (!info.cpu_usage_per_core.empty()) 
        {
            std::cout << "各核心CPU使用率: ";
            for (size_t i = 0; i < info.cpu_usage_per_core.size() && i < 4; ++i) 
            {
                if (i > 0) std::cout << ", ";
                std::cout << "Core" << i << ": " << std::fixed << std::setprecision(1) 
                          << info.cpu_usage_per_core[i] << "%";
            }
            if (info.cpu_usage_per_core.size() > 4) 
            {
                std::cout << " ...";
            }
            std::cout << std::endl;
        }
        
        std::cout << "\n2. 测试进程信息获取..." << std::endl;
        
        // 获取进程信息
        ProcessInfoCollector collector;
        std::vector<ProcessInfo> top_cpu = collector.getTopCpuProcesses(5);
        std::vector<ProcessInfo> top_mem = collector.getTopMemoryProcesses(5);
        
        std::cout << "CPU占用最高的进程:" << std::endl;
        for (size_t i = 0; i < top_cpu.size(); ++i) 
        {
            const auto& proc = top_cpu[i];
            std::cout << "  " << (i + 1) << ". " << proc.name 
                      << " (PID: " << proc.pid << ") - CPU: " 
                      << std::fixed << std::setprecision(1) << proc.cpu_usage << "%" << std::endl;
        }
        
        std::cout << "\n内存占用最高的进程:" << std::endl;
        for (size_t i = 0; i < top_mem.size(); ++i) 
        {
            const auto& proc = top_mem[i];
            std::cout << "  " << (i + 1) << ". " << proc.name 
                      << " (PID: " << proc.pid << ") - 内存: " 
                      << std::fixed << std::setprecision(1) << proc.memory_usage << "MB ("
                      << proc.memory_percent << "%)" << std::endl;
        }
        
        std::cout << "\n3. 测试配置管理..." << std::endl;
        
        ConfigManager config_manager;
        const auto& cfg = config_manager.getConfig();
        
        std::cout << "默认阈值设置:" << std::endl;
        std::cout << "  CPU阈值: " << cfg.cpu_threshold << "%" << std::endl;
        std::cout << "  内存阈值: " << cfg.memory_threshold << "%" << std::endl;
        std::cout << "  监控间隔: " << cfg.monitor_interval_ms << "ms" << std::endl;
        
        std::cout << "\n4. 测试告警功能..." << std::endl;
        
        // 模拟告警
        if (info.cpu_usage_total > 1.0 || info.memory_percent > 1.0) 
        {
            AlertInfo alert(ResourceType::CPU, 1.0, info.cpu_usage_total);
            alert.top_processes = top_cpu;
            
            std::cout << "模拟告警信息:" << std::endl;
            std::cout << "  资源类型: " << Utils::resourceTypeToString(alert.resource_type) << std::endl;
            std::cout << "  当前值: " << alert.current_value << "%" << std::endl;
            std::cout << "  阈值: " << alert.threshold << "%" << std::endl;
            
            logger.logAlert(alert);
        }
        
        std::cout << "\n=== 演示完成 ===" << std::endl;
        std::cout << "日志已保存到 demo.log" << std::endl;
        
        logger.shutdown();
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "演示程序异常: " << e.what() << std::endl;
        return 1;
    }
}
