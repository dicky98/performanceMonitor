#include "include/Common.h"
#include "include/ResourceMonitor.h"
#include "include/Logger.h"
#include "include/Config.h"
#include <signal.h>
#include <iostream>
#include <atomic>

using namespace PerformanceMonitor;

std::atomic<bool> g_running(true);

void signalHandler(int signal) 
{
    std::cout << "\n收到信号 " << signal << "，正在退出..." << std::endl;
    g_running.store(false);
}

int main(int argc, char* argv[]) 
{
    try 
    {
        // 设置信号处理
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);
        
        std::cout << "=== 简化版系统资源监控测试 ===" << std::endl;
        
        // 初始化日志
        Logger& logger = Logger::getInstance();
        logger.initialize("test_monitor.log", true, LogLevel::INFO);
        
        // 创建监控器
        ResourceMonitor monitor;
        MonitorConfig config;
        config.enable_gpu = false;  // 禁用GPU避免问题
        config.monitor_interval_ms = 1000;
        config.cpu_threshold = 80.0;
        config.memory_threshold = 85.0;
        monitor.setConfig(config);
        
        std::cout << "开始监控..." << std::endl;
        std::cout << "按 Ctrl+C 停止" << std::endl;
        
        int count = 0;
        while (g_running.load() && count < 30) // 最多运行30秒
        {
            try 
            {
                SystemResourceInfo info = monitor.getCurrentResourceInfo();
                
                std::cout << "[" << Utils::getCurrentTimeString() << "] ";
                std::cout << "CPU: " << std::fixed << std::setprecision(1) << info.cpu_usage_total << "% | ";
                std::cout << "内存: " << std::fixed << std::setprecision(1) << info.memory_percent << "% ";
                std::cout << "(" << (info.memory_used / 1024) << "MB/" << (info.memory_total / 1024) << "MB)";
                std::cout << std::endl;
                
                // 检查阈值
                if (info.cpu_usage_total > config.cpu_threshold) 
                {
                    std::cout << "*** CPU使用率超过阈值! ***" << std::endl;
                }
                if (info.memory_percent > config.memory_threshold) 
                {
                    std::cout << "*** 内存使用率超过阈值! ***" << std::endl;
                }
                
                std::this_thread::sleep_for(std::chrono::seconds(1));
                count++;
            }
            catch (const std::exception& e) 
            {
                std::cerr << "监控异常: " << e.what() << std::endl;
                break;
            }
        }
        
        std::cout << "\n监控结束，正在清理..." << std::endl;
        logger.shutdown();
        std::cout << "程序正常退出" << std::endl;
        
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "程序异常: " << e.what() << std::endl;
        return 1;
    }
}
