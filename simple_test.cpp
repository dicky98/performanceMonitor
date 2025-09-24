#include "include/Common.h"
#include "include/ResourceMonitor.h"
#include <signal.h>
#include <iostream>
#include <atomic>

using namespace PerformanceMonitor;

std::atomic<bool> g_running(true);

void signalHandler(int signal) 
{
    std::cout << "\n收到信号，正在退出..." << std::endl;
    g_running.store(false);
}

int main() 
{
    try 
    {
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);
        
        std::cout << "=== 最简单的资源监控测试 ===" << std::endl;
        
        ResourceMonitor monitor;
        MonitorConfig config;
        config.enable_gpu = false;
        monitor.setConfig(config);
        
        std::cout << "开始监控，按 Ctrl+C 停止..." << std::endl;
        
        int count = 0;
        while (g_running.load() && count < 10) 
        {
            SystemResourceInfo info = monitor.getCurrentResourceInfo();
            
            std::cout << "CPU: " << std::fixed << std::setprecision(1) << info.cpu_usage_total << "% | ";
            std::cout << "内存: " << std::fixed << std::setprecision(1) << info.memory_percent << "%" << std::endl;
            
            std::this_thread::sleep_for(std::chrono::seconds(1));
            count++;
        }
        
        std::cout << "测试完成" << std::endl;
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "异常: " << e.what() << std::endl;
        return 1;
    }
}
