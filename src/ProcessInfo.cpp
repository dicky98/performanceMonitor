#include "ProcessInfo.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <unistd.h>

namespace PerformanceMonitor 
{
    ProcessInfoCollector::ProcessInfoCollector() 
        : last_cache_update_(std::chrono::steady_clock::now())
    {
        // 获取系统时钟频率
        system_hz_ = sysconf(_SC_CLK_TCK);
        if (system_hz_ <= 0) 
        {
            system_hz_ = 100;  // 默认值
        }
        
        // 获取系统总内存
        system_total_memory_ = getSystemTotalMemory();
        
        // 初始化进程缓存
        refreshProcessCache();
    }

    std::vector<ProcessInfo> ProcessInfoCollector::getTopCpuProcesses(int count) 
    {
        return getTopProcesses(ResourceType::CPU, count);
    }

    std::vector<ProcessInfo> ProcessInfoCollector::getTopMemoryProcesses(int count) 
    {
        return getTopProcesses(ResourceType::MEMORY, count);
    }

    std::vector<ProcessInfo> ProcessInfoCollector::getTopProcesses(ResourceType type, int count) 
    {
        refreshProcessCache();
        
        std::vector<ProcessInfo> processes;
        
        {
            std::lock_guard<std::mutex> lock(cache_mutex_);
            
            // 从缓存中提取进程信息
            for (const auto& entry : process_cache_) 
            {
                processes.push_back(entry.second.info);
            }
        }
        
        // 根据资源类型排序
        if (type == ResourceType::CPU) 
        {
            std::sort(processes.begin(), processes.end(),
                     [](const ProcessInfo& a, const ProcessInfo& b) 
                     {
                         return a.cpu_usage > b.cpu_usage;
                     });
        }
        else if (type == ResourceType::MEMORY) 
        {
            std::sort(processes.begin(), processes.end(),
                     [](const ProcessInfo& a, const ProcessInfo& b) 
                     {
                         return a.memory_percent > b.memory_percent;
                     });
        }
        
        // 返回前N个进程
        if (count > 0 && static_cast<size_t>(count) < processes.size()) 
        {
            processes.resize(count);
        }
        
        return processes;
    }

    std::vector<ProcessInfo> ProcessInfoCollector::getAllProcesses() 
    {
        refreshProcessCache();
        
        std::vector<ProcessInfo> processes;
        
        {
            std::lock_guard<std::mutex> lock(cache_mutex_);
            
            for (const auto& entry : process_cache_) 
            {
                processes.push_back(entry.second.info);
            }
        }
        
        return processes;
    }

    ProcessInfo ProcessInfoCollector::getProcessInfo(int pid) 
    {
        ProcessInfo info;
        
        if (!processExists(pid)) 
        {
            return info;
        }
        
        if (!readProcessStat(pid, info)) 
        {
            return info;
        }
        
        if (!readProcessStatus(pid, info)) 
        {
            // 如果读取status失败，尝试从stat获取基本信息
            info.name = readProcessName(pid);
        }
        
        return info;
    }

    void ProcessInfoCollector::refreshProcessCache() 
    {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - last_cache_update_);
        
        if (elapsed.count() < CACHE_REFRESH_INTERVAL_MS) 
        {
            return;  // 缓存还未过期
        }
        
        std::lock_guard<std::mutex> lock(cache_mutex_);
        
        // 获取所有进程PID
        std::vector<int> pids = getAllPids();
        
        // 清理不存在的进程
        for (auto it = process_cache_.begin(); it != process_cache_.end();) 
        {
            if (std::find(pids.begin(), pids.end(), it->first) == pids.end()) 
            {
                it = process_cache_.erase(it);
            }
            else 
            {
                ++it;
            }
        }
        
        // 更新进程信息
        for (int pid : pids) 
        {
            ProcessInfo info;
            if (readProcessStat(pid, info) && readProcessStatus(pid, info)) 
            {
                auto& cache_entry = process_cache_[pid];
                cache_entry.info = info;
                cache_entry.last_update = now;
            }
        }
        
        last_cache_update_ = now;
    }

    bool ProcessInfoCollector::readProcessStat(int pid, ProcessInfo& info) 
    {
        std::string stat_path = "/proc/" + std::to_string(pid) + "/stat";
        std::ifstream file(stat_path);
        
        if (!file.is_open()) 
        {
            return false;
        }
        
        std::string line;
        if (!std::getline(file, line)) 
        {
            return false;
        }
        
        unsigned long utime, stime, vsize;
        long rss;
        
        if (!parseProcStat(line, utime, stime, vsize, rss)) 
        {
            return false;
        }
        
        info.pid = pid;
        info.name = readProcessName(pid);
        
        // 计算CPU使用率
        info.cpu_usage = calculateCpuUsage(pid, utime, stime);
        
        // 计算内存使用情况
        info.memory_usage = (rss * getpagesize()) / (1024.0 * 1024.0);  // 转换为MB
        info.memory_percent = system_total_memory_ > 0 ? 
            (100.0 * rss * getpagesize() / 1024) / system_total_memory_ : 0.0;
        
        return true;
    }

    bool ProcessInfoCollector::readProcessStatus(int pid, ProcessInfo& info) 
    {
        std::string status_path = "/proc/" + std::to_string(pid) + "/status";
        std::ifstream file(status_path);
        
        if (!file.is_open()) 
        {
            return false;
        }
        
        std::string line;
        while (std::getline(file, line)) 
        {
            if (line.find("Name:") == 0) 
            {
                std::istringstream iss(line);
                std::string name_label;
                iss >> name_label >> info.name;
                break;
            }
        }
        
        return true;
    }

    std::string ProcessInfoCollector::readProcessName(int pid) 
    {
        std::string comm_path = "/proc/" + std::to_string(pid) + "/comm";
        std::ifstream file(comm_path);
        
        if (!file.is_open()) 
        {
            return "unknown";
        }
        
        std::string name;
        if (std::getline(file, name)) 
        {
            // 移除换行符
            if (!name.empty() && name.back() == '\n') 
            {
                name.pop_back();
            }
            return name;
        }
        
        return "unknown";
    }

    double ProcessInfoCollector::calculateCpuUsage(int pid, unsigned long utime, unsigned long stime) 
    {
        auto& cache_entry = process_cache_[pid];
        auto now = std::chrono::steady_clock::now();
        
        unsigned long total_time = utime + stime;
        
        if (cache_entry.prev_utime == 0 && cache_entry.prev_stime == 0) 
        {
            // 第一次计算，保存当前值
            cache_entry.prev_utime = utime;
            cache_entry.prev_stime = stime;
            cache_entry.last_update = now;
            return 0.0;
        }
        
        unsigned long prev_total = cache_entry.prev_utime + cache_entry.prev_stime;
        unsigned long time_diff = total_time - prev_total;
        
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - cache_entry.last_update);
        
        double cpu_usage = 0.0;
        if (elapsed.count() > 0) 
        {
            // CPU使用率 = (时间差 / 系统时钟频率) / 实际时间差 * 100
            double seconds = elapsed.count() / 1000.0;
            cpu_usage = (time_diff / static_cast<double>(system_hz_)) / seconds * 100.0;
        }
        
        // 更新缓存
        cache_entry.prev_utime = utime;
        cache_entry.prev_stime = stime;
        cache_entry.last_update = now;
        
        return std::max(0.0, std::min(100.0, cpu_usage));
    }

    unsigned long ProcessInfoCollector::getSystemTotalMemory()
    {
        std::ifstream file("/proc/meminfo");
        if (!file.is_open())
        {
            return 0;
        }

        std::string line;
        while (std::getline(file, line))
        {
            if (line.find("MemTotal:") == 0)
            {
                std::istringstream iss(line);
                std::string name, unit;
                unsigned long total;
                iss >> name >> total >> unit;
                return total;  // 返回KB
            }
        }

        return 0;
    }

    bool ProcessInfoCollector::parseProcStat(const std::string& stat_content,
                                           unsigned long& utime, unsigned long& stime,
                                           unsigned long& vsize, long& rss)
    {
        std::istringstream iss(stat_content);
        std::string token;

        // /proc/[pid]/stat格式说明：
        // 字段索引从1开始，我们需要的字段：
        // 14: utime - 用户态时间
        // 15: stime - 内核态时间
        // 23: vsize - 虚拟内存大小
        // 24: rss - 物理内存页数

        for (int i = 1; i <= 24; ++i)
        {
            if (!(iss >> token))
            {
                return false;
            }

            try
            {
                switch (i)
                {
                    case 14:
                        utime = std::stoul(token);
                        break;
                    case 15:
                        stime = std::stoul(token);
                        break;
                    case 23:
                        vsize = std::stoul(token);
                        break;
                    case 24:
                        rss = std::stol(token);
                        break;
                }
            }
            catch (const std::exception&)
            {
                return false;
            }
        }

        return true;
    }

    std::vector<int> ProcessInfoCollector::getAllPids()
    {
        std::vector<int> pids;

        DIR* proc_dir = opendir("/proc");
        if (!proc_dir)
        {
            return pids;
        }

        struct dirent* entry;
        while ((entry = readdir(proc_dir)) != nullptr)
        {
            // 检查是否为数字目录名（PID）
            std::string name(entry->d_name);
            if (std::all_of(name.begin(), name.end(), ::isdigit))
            {
                try
                {
                    int pid = std::stoi(name);
                    if (pid > 0)
                    {
                        pids.push_back(pid);
                    }
                }
                catch (const std::exception&)
                {
                    // 忽略转换错误
                }
            }
        }

        closedir(proc_dir);
        return pids;
    }

    bool ProcessInfoCollector::processExists(int pid)
    {
        std::string proc_path = "/proc/" + std::to_string(pid);
        struct stat st;
        return stat(proc_path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    }
}
