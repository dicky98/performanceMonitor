#include "include/Common.h"
#include "include/ResourceMonitor.h"
#include "include/Config.h"
#include <signal.h>
#include <iostream>
#include <atomic>
#include <iomanip>

using namespace PerformanceMonitor;

std::atomic<bool> g_running(true);
std::unique_ptr<ResourceMonitor> g_monitor;

void signalHandler(int signal) 
{
    std::cout << "\n收到停止信号 (" << signal << ")，正在关闭监控程序..." << std::endl;
    g_running.store(false);
}

void setupSignalHandlers() 
{
    struct sigaction sa;
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    signal(SIGPIPE, SIG_IGN);
}

void printStatus(const SystemResourceInfo& info) 
{
    std::cout << "[" << Utils::getCurrentTimeString() << "] ";
    std::cout << "CPU: " << std::fixed << std::setprecision(1) << info.cpu_usage_total << "% | ";
    std::cout << "内存: " << std::fixed << std::setprecision(1) << info.memory_percent << "% ";
    std::cout << "(" << (info.memory_used / 1024) << "MB/" << (info.memory_total / 1024) << "MB)";
    
    if (info.gpu_available) 
    {
        std::cout << " | GPU: " << std::fixed << std::setprecision(1) << info.gpu_usage << "%";
        std::cout << " | 显存: " << std::fixed << std::setprecision(1) << info.vram_percent << "%";
        std::cout << " (" << info.vram_used << "MB/" << info.vram_total << "MB)";
    }
    
    std::cout << std::endl;
}

void alertCallback(const std::string& resource_type, double usage, double threshold)
{
    std::cout << "\n*** 告警 *** " << resource_type << " 使用率超过阈值: "
              << std::fixed << std::setprecision(1) << usage << "% (阈值: "
              << std::fixed << std::setprecision(1) << threshold << "%)" << std::endl;
    std::cout << std::endl;
}

int main(int argc, char* argv[]) 
{
    try 
    {
        setupSignalHandlers();
        
        std::cout << "=== 系统资源监控程序 ===" << std::endl;
        std::cout << "版本: 1.0.0 (修复版)" << std::endl;
        std::cout << "按 Ctrl+C 停止监控" << std::endl;
        std::cout << "========================" << std::endl;
        
        // 解析配置
        ConfigManager config_manager;
        if (!config_manager.parseCommandLine(argc, argv)) 
        {
            return 1;
        }
        
        MonitorConfig config = config_manager.getConfig();
        
        // 显示配置
        std::cout << "监控配置:" << std::endl;
        std::cout << "  CPU阈值: " << config.cpu_threshold << "%" << std::endl;
        std::cout << "  内存阈值: " << config.memory_threshold << "%" << std::endl;
        if (config.enable_gpu) 
        {
            std::cout << "  GPU阈值: " << config.gpu_threshold << "%" << std::endl;
            std::cout << "  显存阈值: " << config.vram_threshold << "%" << std::endl;
        }
        std::cout << "  监控间隔: " << config.monitor_interval_ms << "ms" << std::endl;
        std::cout << std::endl;
        
        // 创建监控器
        g_monitor = std::make_unique<ResourceMonitor>();
        g_monitor->setConfig(config);
        
        std::cout << "开始监控..." << std::endl;
        
        // 主监控循环
        int count = 0;
        while (g_running.load()) 
        {
            try 
            {
                SystemResourceInfo info = g_monitor->getCurrentResourceInfo();
                printStatus(info);
                
                // 检查阈值
                if (info.cpu_usage_total > config.cpu_threshold)
                {
                    alertCallback("CPU", info.cpu_usage_total, config.cpu_threshold);
                }

                if (info.memory_percent > config.memory_threshold)
                {
                    alertCallback("内存", info.memory_percent, config.memory_threshold);
                }

                if (config.enable_gpu && info.gpu_available)
                {
                    if (info.gpu_usage > config.gpu_threshold)
                    {
                        alertCallback("GPU", info.gpu_usage, config.gpu_threshold);
                    }

                    if (info.vram_percent > config.vram_threshold)
                    {
                        alertCallback("显存", info.vram_percent, config.vram_threshold);
                    }
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(config.monitor_interval_ms));
                count++;
            }
            catch (const std::exception& e) 
            {
                std::cerr << "监控异常: " << e.what() << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }
        
        std::cout << "\n正在停止监控..." << std::endl;
        g_monitor.reset();
        std::cout << "监控已停止，程序安全退出" << std::endl;
        
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "程序异常: " << e.what() << std::endl;
        return 1;
    }
}
