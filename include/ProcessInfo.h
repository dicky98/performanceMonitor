#pragma once

#include "Common.h"

namespace PerformanceMonitor 
{
    class ProcessInfoCollector 
    {
    public:
        ProcessInfoCollector();
        ~ProcessInfoCollector() = default;
        
        // 获取占用CPU最高的前N个进程
        std::vector<ProcessInfo> getTopCpuProcesses(int count = 5);
        
        // 获取占用内存最高的前N个进程
        std::vector<ProcessInfo> getTopMemoryProcesses(int count = 5);
        
        // 获取指定资源类型的前N个进程
        std::vector<ProcessInfo> getTopProcesses(ResourceType type, int count = 5);
        
        // 获取所有进程信息
        std::vector<ProcessInfo> getAllProcesses();
        
        // 获取单个进程信息
        ProcessInfo getProcessInfo(int pid);
        
        // 刷新进程信息缓存
        void refreshProcessCache();
        
    private:
        // 从/proc/[pid]/stat读取进程信息
        bool readProcessStat(int pid, ProcessInfo& info);
        
        // 从/proc/[pid]/status读取进程状态信息
        bool readProcessStatus(int pid, ProcessInfo& info);
        
        // 从/proc/[pid]/comm读取进程名称
        std::string readProcessName(int pid);
        
        // 计算进程CPU使用率
        double calculateCpuUsage(int pid, unsigned long utime, unsigned long stime);
        
        // 获取系统总内存
        unsigned long getSystemTotalMemory();
        
        // 解析/proc/[pid]/stat文件
        bool parseProcStat(const std::string& stat_content, 
                          unsigned long& utime, unsigned long& stime, 
                          unsigned long& vsize, long& rss);
        
        // 获取所有进程PID列表
        std::vector<int> getAllPids();
        
        // 检查进程是否存在
        bool processExists(int pid);
        
        // 进程信息缓存
        struct ProcessCacheEntry 
        {
            ProcessInfo info;
            unsigned long prev_utime;
            unsigned long prev_stime;
            std::chrono::steady_clock::time_point last_update;
            
            ProcessCacheEntry() : prev_utime(0), prev_stime(0), 
                                last_update(std::chrono::steady_clock::now()) {}
        };
        
        std::map<int, ProcessCacheEntry> process_cache_;
        std::chrono::steady_clock::time_point last_cache_update_;
        unsigned long system_total_memory_;
        unsigned long system_hz_;  // 系统时钟频率
        
        // 互斥锁
        mutable std::mutex cache_mutex_;
        
        // 常量
        static constexpr int CACHE_REFRESH_INTERVAL_MS = 500;  // 缓存刷新间隔
    };
}
