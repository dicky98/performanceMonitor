#pragma once

#include "Common.h"
#include <atomic>
#include <thread>
#include <functional>

namespace PerformanceMonitor 
{
    class ResourceMonitor 
    {
    public:
        // 构造函数和析构函数
        ResourceMonitor();
        ~ResourceMonitor();
        
        // 禁用拷贝构造和赋值
        ResourceMonitor(const ResourceMonitor&) = delete;
        ResourceMonitor& operator=(const ResourceMonitor&) = delete;
        
        // 启动和停止监控
        bool start();
        void stop();
        bool isRunning() const { return running_.load(); }
        
        // 设置配置
        void setConfig(const MonitorConfig& config) { config_ = config; }
        const MonitorConfig& getConfig() const { return config_; }
        
        // 设置告警回调函数
        void setAlertCallback(std::function<void(const AlertInfo&)> callback) 
        {
            alert_callback_ = callback;
        }
        
        // 获取当前系统资源信息
        SystemResourceInfo getCurrentResourceInfo();
        
        // 单次检查资源使用情况
        void checkResources();
        
    private:
        // 监控线程函数
        void monitorLoop();
        
        // 各种资源监控函数
        double getCpuUsage();
        std::vector<double> getCpuUsagePerCore();
        void getMemoryInfo(unsigned long& total, unsigned long& used, double& percent);
        bool getGpuInfo(double& usage, unsigned long& vram_total, unsigned long& vram_used, double& vram_percent);
        
        // 检查是否超过阈值
        bool checkThreshold(ResourceType type, double current_value, double threshold);
        
        // 触发告警
        void triggerAlert(ResourceType type, double current_value, double threshold);
        
        // 读取/proc文件系统信息
        bool readProcStat(std::vector<std::vector<unsigned long>>& cpu_times);
        bool readProcMeminfo(unsigned long& total, unsigned long& available);
        
        // GPU相关函数
        bool isNvidiaGpuAvailable();
        bool getNvidiaGpuInfo(double& usage, unsigned long& vram_total, unsigned long& vram_used);
        
        // 成员变量
        MonitorConfig config_;                          // 配置信息
        std::atomic<bool> running_;                     // 运行状态
        std::thread monitor_thread_;                    // 监控线程
        std::function<void(const AlertInfo&)> alert_callback_; // 告警回调
        
        // CPU监控相关
        std::vector<std::vector<unsigned long>> prev_cpu_times_; // 上次CPU时间
        std::chrono::steady_clock::time_point last_cpu_check_;   // 上次CPU检查时间
        
        // 告警冷却
        std::map<ResourceType, std::chrono::steady_clock::time_point> last_alert_time_;
        
        // 互斥锁
        mutable std::mutex data_mutex_;
    };
}
