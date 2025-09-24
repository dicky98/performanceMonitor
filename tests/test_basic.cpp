#include "../include/Common.h"
#include "../include/ResourceMonitor.h"
#include "../include/ProcessInfo.h"
#include "../include/Logger.h"
#include "../include/Config.h"
#include <iostream>
#include <cassert>

using namespace PerformanceMonitor;

void testLogger() 
{
    std::cout << "测试日志系统..." << std::endl;
    
    Logger& logger = Logger::getInstance();
    bool result = logger.initialize("test_logs/test.log", true, LogLevel::DEBUG);
    assert(result && "日志系统初始化失败");
    
    logger.info("这是一条测试信息");
    logger.warning("这是一条警告信息");
    logger.error("这是一条错误信息");
    
    logger.shutdown();
    std::cout << "日志系统测试通过" << std::endl;
}

void testConfig() 
{
    std::cout << "测试配置管理..." << std::endl;
    
    ConfigManager config_manager;
    MonitorConfig config = config_manager.getConfig();
    
    // 验证默认配置
    assert(config.cpu_threshold == 80.0);
    assert(config.memory_threshold == 85.0);
    assert(config.monitor_interval_ms == 1000);
    
    std::cout << "配置管理测试通过" << std::endl;
}

void testProcessInfo() 
{
    std::cout << "测试进程信息收集..." << std::endl;
    
    ProcessInfoCollector collector;
    
    // 获取当前进程信息
    ProcessInfo info = collector.getProcessInfo(getpid());
    assert(info.pid == getpid());
    assert(!info.name.empty());
    
    // 获取前5个CPU占用最高的进程
    std::vector<ProcessInfo> top_processes = collector.getTopCpuProcesses(5);
    assert(top_processes.size() <= 5);
    
    std::cout << "找到 " << top_processes.size() << " 个进程" << std::endl;
    for (const auto& proc : top_processes) 
    {
        std::cout << "  PID: " << proc.pid << ", 名称: " << proc.name 
                  << ", CPU: " << proc.cpu_usage << "%" << std::endl;
    }
    
    std::cout << "进程信息收集测试通过" << std::endl;
}

void testResourceMonitor() 
{
    std::cout << "测试资源监控..." << std::endl;
    
    ResourceMonitor monitor;
    MonitorConfig config;
    config.enable_gpu = false;  // 禁用GPU监控以避免依赖问题
    config.monitor_interval_ms = 500;
    monitor.setConfig(config);
    
    // 获取当前资源信息
    SystemResourceInfo info = monitor.getCurrentResourceInfo();
    
    std::cout << "CPU使用率: " << info.cpu_usage_total << "%" << std::endl;
    std::cout << "内存使用率: " << info.memory_percent << "%" << std::endl;
    std::cout << "内存使用: " << (info.memory_used / 1024) << "MB / " 
              << (info.memory_total / 1024) << "MB" << std::endl;
    
    // 验证数据合理性
    assert(info.cpu_usage_total >= 0.0 && info.cpu_usage_total <= 100.0);
    assert(info.memory_percent >= 0.0 && info.memory_percent <= 100.0);
    assert(info.memory_total > 0);
    
    std::cout << "资源监控测试通过" << std::endl;
}

void testUtils() 
{
    std::cout << "测试工具函数..." << std::endl;
    
    // 测试时间字符串
    std::string time_str = Utils::getCurrentTimeString();
    assert(!time_str.empty());
    std::cout << "当前时间: " << time_str << std::endl;
    
    // 测试字符串分割
    std::vector<std::string> tokens = Utils::split("a,b,c", ',');
    assert(tokens.size() == 3);
    assert(tokens[0] == "a");
    assert(tokens[1] == "b");
    assert(tokens[2] == "c");
    
    // 测试字符串去空白
    std::string trimmed = Utils::trim("  hello world  ");
    assert(trimmed == "hello world");
    
    std::cout << "工具函数测试通过" << std::endl;
}

int main() 
{
    try 
    {
        std::cout << "开始基础功能测试..." << std::endl;
        std::cout << "========================" << std::endl;
        
        testUtils();
        std::cout << std::endl;
        
        testLogger();
        std::cout << std::endl;
        
        testConfig();
        std::cout << std::endl;
        
        testProcessInfo();
        std::cout << std::endl;
        
        testResourceMonitor();
        std::cout << std::endl;
        
        std::cout << "========================" << std::endl;
        std::cout << "所有测试通过！" << std::endl;
        
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "测试失败: " << e.what() << std::endl;
        return 1;
    }
    catch (...) 
    {
        std::cerr << "未知测试错误" << std::endl;
        return 1;
    }
}
