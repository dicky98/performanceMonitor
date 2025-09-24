#include "Common.h"
#include "ResourceMonitor.h"
#include "Logger.h"
#include "Config.h"
#include <signal.h>
#include <iostream>
#include <atomic>

using namespace PerformanceMonitor;

// 全局变量用于信号处理
std::atomic<bool> g_running(true);
std::unique_ptr<ResourceMonitor> g_monitor;

// 信号处理函数
void signalHandler(int signal) 
{
    switch (signal) 
    {
        case SIGINT:
        case SIGTERM:
            std::cout << "\n收到停止信号，正在关闭监控程序..." << std::endl;
            g_running.store(false);
            if (g_monitor) 
            {
                g_monitor->stop();
            }
            break;
        default:
            break;
    }
}

// 设置信号处理
void setupSignalHandlers() 
{
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 忽略SIGPIPE信号
    signal(SIGPIPE, SIG_IGN);
}

// 告警回调函数
void alertCallback(const AlertInfo& alert) 
{
    // 这里可以添加额外的告警处理逻辑
    // 例如发送邮件、推送通知等
    
    std::cout << "\n=== 资源告警 ===" << std::endl;
    std::cout << "时间: " << Utils::getCurrentTimeString() << std::endl;
    std::cout << "资源: " << Utils::resourceTypeToString(alert.resource_type) << std::endl;
    std::cout << "当前值: " << std::fixed << std::setprecision(1) << alert.current_value << "%" << std::endl;
    std::cout << "阈值: " << std::fixed << std::setprecision(1) << alert.threshold << "%" << std::endl;
    
    if (!alert.top_processes.empty()) 
    {
        std::cout << "占用最高的进程:" << std::endl;
        for (size_t i = 0; i < alert.top_processes.size(); ++i) 
        {
            const auto& proc = alert.top_processes[i];
            std::cout << "  " << (i + 1) << ". " << proc.name 
                      << " (PID: " << proc.pid << ")";
            
            if (alert.resource_type == ResourceType::CPU) 
            {
                std::cout << " - CPU: " << std::fixed << std::setprecision(1) 
                          << proc.cpu_usage << "%";
            }
            else if (alert.resource_type == ResourceType::MEMORY) 
            {
                std::cout << " - 内存: " << std::fixed << std::setprecision(1) 
                          << proc.memory_usage << "MB (" << proc.memory_percent << "%)";
            }
            
            std::cout << std::endl;
        }
    }
    std::cout << "================" << std::endl;
}

// 打印系统信息
void printSystemInfo() 
{
    std::cout << "系统资源监控程序启动" << std::endl;
    std::cout << "版本: 1.0.0" << std::endl;
    std::cout << "编译时间: " << __DATE__ << " " << __TIME__ << std::endl;
    std::cout << "支持的功能:" << std::endl;
    std::cout << "  - CPU监控 (整体和各核心)" << std::endl;
    std::cout << "  - 内存监控" << std::endl;
    std::cout << "  - GPU监控 (NVIDIA)" << std::endl;
    std::cout << "  - 显存监控" << std::endl;
    std::cout << "  - 进程信息追踪" << std::endl;
    std::cout << "  - 智能告警" << std::endl;
    std::cout << "  - 日志记录" << std::endl;
    std::cout << "按 Ctrl+C 停止监控" << std::endl;
    std::cout << "========================" << std::endl;
}

// 打印实时状态
void printRealTimeStatus(const SystemResourceInfo& info) 
{
    // 清屏并移动光标到顶部
    std::cout << "\033[2J\033[H";
    
    std::cout << "=== 系统资源实时监控 ===" << std::endl;
    std::cout << "时间: " << Utils::getCurrentTimeString() << std::endl;
    std::cout << std::endl;
    
    // CPU信息
    std::cout << "CPU 使用率: " << std::fixed << std::setprecision(1) 
              << info.cpu_usage_total << "%" << std::endl;
    
    if (!info.cpu_usage_per_core.empty()) 
    {
        std::cout << "各核心: ";
        for (size_t i = 0; i < info.cpu_usage_per_core.size(); ++i) 
        {
            if (i > 0) std::cout << ", ";
            std::cout << "Core" << i << ": " << std::fixed << std::setprecision(1) 
                      << info.cpu_usage_per_core[i] << "%";
        }
        std::cout << std::endl;
    }
    
    // 内存信息
    std::cout << "内存使用: " << std::fixed << std::setprecision(1) 
              << info.memory_percent << "% ";
    std::cout << "(" << (info.memory_used / 1024) << "MB / " 
              << (info.memory_total / 1024) << "MB)" << std::endl;
    
    // GPU信息
    if (info.gpu_available) 
    {
        std::cout << "GPU 使用率: " << std::fixed << std::setprecision(1) 
                  << info.gpu_usage << "%" << std::endl;
        std::cout << "显存使用: " << std::fixed << std::setprecision(1) 
                  << info.vram_percent << "% ";
        std::cout << "(" << info.vram_used << "MB / " 
                  << info.vram_total << "MB)" << std::endl;
    }
    else 
    {
        std::cout << "GPU: 不可用或未检测到" << std::endl;
    }
    
    std::cout << std::endl;
    std::cout << "按 Ctrl+C 停止监控..." << std::endl;
    std::cout << "========================" << std::endl;
}

int main(int argc, char* argv[]) 
{
    try 
    {
        // 设置信号处理
        setupSignalHandlers();
        
        // 解析配置
        ConfigManager config_manager;
        if (!config_manager.parseCommandLine(argc, argv)) 
        {
            return 1;
        }
        
        const auto& config = config_manager.getConfig();
        
        // 初始化日志系统
        Logger& logger = Logger::getInstance();
        LogLevel log_level = LogLevel::INFO;
        if (config.log_level == "debug") log_level = LogLevel::DEBUG;
        else if (config.log_level == "warning") log_level = LogLevel::WARNING;
        else if (config.log_level == "error") log_level = LogLevel::ERROR;
        
        if (!logger.initialize(config.log_file, config.console_output, log_level,
                              config.max_log_size_mb, config.max_log_files)) 
        {
            std::cerr << "日志系统初始化失败" << std::endl;
            return 1;
        }
        
        // 打印系统信息
        printSystemInfo();
        
        // 如果是详细模式，打印配置信息
        if (config.log_level == "debug") 
        {
            config_manager.printConfig();
            std::cout << std::endl;
        }
        
        // 创建资源监控器
        g_monitor = std::make_unique<ResourceMonitor>();
        g_monitor->setConfig(config);
        g_monitor->setAlertCallback(alertCallback);
        
        // 启动监控
        if (!g_monitor->start()) 
        {
            LOG_ERROR("启动资源监控失败");
            return 1;
        }
        
        LOG_INFO("系统资源监控已启动");
        
        // 主循环 - 显示实时状态
        while (g_running.load()) 
        {
            if (config.console_output && config.log_level == "debug") 
            {
                SystemResourceInfo info = g_monitor->getCurrentResourceInfo();
                printRealTimeStatus(info);
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        // 停止监控
        g_monitor->stop();
        g_monitor.reset();
        
        LOG_INFO("系统资源监控已停止");
        logger.shutdown();
        
        std::cout << "程序已安全退出" << std::endl;
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "程序异常: " << e.what() << std::endl;
        return 1;
    }
    catch (...) 
    {
        std::cerr << "未知异常" << std::endl;
        return 1;
    }
}
