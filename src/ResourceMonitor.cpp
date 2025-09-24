#include "ResourceMonitor.h"
#include "ProcessInfo.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>

namespace PerformanceMonitor 
{
    ResourceMonitor::ResourceMonitor() 
        : running_(false), last_cpu_check_(std::chrono::steady_clock::now())
    {
        // 初始化CPU时间数据
        readProcStat(prev_cpu_times_);
    }

    ResourceMonitor::~ResourceMonitor() 
    {
        stop();
    }

    bool ResourceMonitor::start() 
    {
        if (running_.load()) 
        {
            LOG_WARNING("资源监控已经在运行中");
            return false;
        }
        
        LOG_INFO("启动系统资源监控...");
        running_.store(true);
        
        try 
        {
            monitor_thread_ = std::thread(&ResourceMonitor::monitorLoop, this);
            LOG_INFO("资源监控启动成功");
            return true;
        }
        catch (const std::exception& e) 
        {
            LOG_ERROR_F("启动监控线程失败: %s", e.what());
            running_.store(false);
            return false;
        }
    }

    void ResourceMonitor::stop() 
    {
        if (!running_.load()) 
        {
            return;
        }
        
        LOG_INFO("停止系统资源监控...");
        running_.store(false);
        
        if (monitor_thread_.joinable()) 
        {
            monitor_thread_.join();
        }
        
        LOG_INFO("资源监控已停止");
    }

    void ResourceMonitor::monitorLoop() 
    {
        while (running_.load()) 
        {
            try 
            {
                checkResources();
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(config_.monitor_interval_ms));
            }
            catch (const std::exception& e) 
            {
                LOG_ERROR_F("监控循环异常: %s", e.what());
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }
    }

    void ResourceMonitor::checkResources() 
    {
        SystemResourceInfo info = getCurrentResourceInfo();
        
        // 检查CPU阈值
        if (checkThreshold(ResourceType::CPU, info.cpu_usage_total, config_.cpu_threshold)) 
        {
            triggerAlert(ResourceType::CPU, info.cpu_usage_total, config_.cpu_threshold);
        }
        
        // 检查内存阈值
        if (checkThreshold(ResourceType::MEMORY, info.memory_percent, config_.memory_threshold)) 
        {
            triggerAlert(ResourceType::MEMORY, info.memory_percent, config_.memory_threshold);
        }
        
        // 检查GPU阈值
        if (config_.enable_gpu && info.gpu_available) 
        {
            if (checkThreshold(ResourceType::GPU, info.gpu_usage, config_.gpu_threshold)) 
            {
                triggerAlert(ResourceType::GPU, info.gpu_usage, config_.gpu_threshold);
            }
            
            // 检查显存阈值
            if (checkThreshold(ResourceType::VRAM, info.vram_percent, config_.vram_threshold)) 
            {
                triggerAlert(ResourceType::VRAM, info.vram_percent, config_.vram_threshold);
            }
        }
    }

    SystemResourceInfo ResourceMonitor::getCurrentResourceInfo() 
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        SystemResourceInfo info;
        
        // 获取CPU信息
        info.cpu_usage_total = getCpuUsage();
        if (config_.enable_per_core_cpu) 
        {
            info.cpu_usage_per_core = getCpuUsagePerCore();
        }
        
        // 获取内存信息
        getMemoryInfo(info.memory_total, info.memory_used, info.memory_percent);
        
        // 获取GPU信息
        if (config_.enable_gpu) 
        {
            info.gpu_available = getGpuInfo(info.gpu_usage, info.vram_total, 
                                          info.vram_used, info.vram_percent);
        }
        
        info.timestamp = std::chrono::system_clock::now();
        return info;
    }

    double ResourceMonitor::getCpuUsage() 
    {
        std::vector<std::vector<unsigned long>> current_cpu_times;
        if (!readProcStat(current_cpu_times) || current_cpu_times.empty()) 
        {
            return 0.0;
        }
        
        if (prev_cpu_times_.empty() || prev_cpu_times_.size() != current_cpu_times.size()) 
        {
            prev_cpu_times_ = current_cpu_times;
            return 0.0;
        }
        
        // 计算总CPU使用率（第一行是总计）
        const auto& prev_total = prev_cpu_times_[0];
        const auto& curr_total = current_cpu_times[0];
        
        unsigned long prev_idle = prev_total[3] + prev_total[4];  // idle + iowait
        unsigned long curr_idle = curr_total[3] + curr_total[4];
        
        unsigned long prev_total_time = 0, curr_total_time = 0;
        for (size_t i = 0; i < std::min(prev_total.size(), curr_total.size()); ++i) 
        {
            prev_total_time += prev_total[i];
            curr_total_time += curr_total[i];
        }
        
        unsigned long total_diff = curr_total_time - prev_total_time;
        unsigned long idle_diff = curr_idle - prev_idle;
        
        double usage = 0.0;
        if (total_diff > 0) 
        {
            usage = 100.0 * (total_diff - idle_diff) / total_diff;
        }
        
        prev_cpu_times_ = current_cpu_times;
        return std::max(0.0, std::min(100.0, usage));
    }

    std::vector<double> ResourceMonitor::getCpuUsagePerCore() 
    {
        std::vector<double> core_usage;
        std::vector<std::vector<unsigned long>> current_cpu_times;
        
        if (!readProcStat(current_cpu_times) || current_cpu_times.size() <= 1) 
        {
            return core_usage;
        }
        
        if (prev_cpu_times_.size() != current_cpu_times.size()) 
        {
            prev_cpu_times_ = current_cpu_times;
            return core_usage;
        }
        
        // 跳过第一行（总计），从第二行开始是各个核心
        for (size_t i = 1; i < current_cpu_times.size(); ++i) 
        {
            const auto& prev_core = prev_cpu_times_[i];
            const auto& curr_core = current_cpu_times[i];
            
            unsigned long prev_idle = prev_core[3] + prev_core[4];
            unsigned long curr_idle = curr_core[3] + curr_core[4];
            
            unsigned long prev_total = 0, curr_total = 0;
            for (size_t j = 0; j < std::min(prev_core.size(), curr_core.size()); ++j) 
            {
                prev_total += prev_core[j];
                curr_total += curr_core[j];
            }
            
            unsigned long total_diff = curr_total - prev_total;
            unsigned long idle_diff = curr_idle - prev_idle;
            
            double usage = 0.0;
            if (total_diff > 0) 
            {
                usage = 100.0 * (total_diff - idle_diff) / total_diff;
            }
            
            core_usage.push_back(std::max(0.0, std::min(100.0, usage)));
        }
        
        return core_usage;
    }

    void ResourceMonitor::getMemoryInfo(unsigned long& total, unsigned long& used, double& percent) 
    {
        unsigned long available = 0;
        if (!readProcMeminfo(total, available)) 
        {
            total = used = 0;
            percent = 0.0;
            return;
        }
        
        used = total - available;
        percent = total > 0 ? (100.0 * used / total) : 0.0;
    }

    bool ResourceMonitor::getGpuInfo(double& usage, unsigned long& vram_total, 
                                   unsigned long& vram_used, double& vram_percent) 
    {
        usage = 0.0;
        vram_total = vram_used = 0;
        vram_percent = 0.0;
        
        if (!isNvidiaGpuAvailable()) 
        {
            return false;
        }
        
        return getNvidiaGpuInfo(usage, vram_total, vram_used);
    }

    bool ResourceMonitor::checkThreshold(ResourceType type, double current_value, double threshold) 
    {
        if (current_value <= threshold) 
        {
            return false;
        }
        
        // 检查告警冷却时间
        auto now = std::chrono::steady_clock::now();
        auto it = last_alert_time_.find(type);
        
        if (it != last_alert_time_.end()) 
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - it->second);
            if (elapsed.count() < config_.alert_cooldown_seconds) 
            {
                return false;  // 还在冷却期内
            }
        }
        
        return true;
    }

    void ResourceMonitor::triggerAlert(ResourceType type, double current_value, double threshold)
    {
        AlertInfo alert(type, threshold, current_value);

        // 获取占用资源最高的进程
        ProcessInfoCollector collector;
        alert.top_processes = collector.getTopProcesses(type, config_.top_processes_count);

        // 记录告警时间
        last_alert_time_[type] = std::chrono::steady_clock::now();

        // 记录日志
        Logger::getInstance().logAlert(alert);

        // 调用回调函数
        if (alert_callback_)
        {
            alert_callback_(alert);
        }
    }

    bool ResourceMonitor::readProcStat(std::vector<std::vector<unsigned long>>& cpu_times)
    {
        std::ifstream file("/proc/stat");
        if (!file.is_open())
        {
            return false;
        }

        cpu_times.clear();
        std::string line;

        while (std::getline(file, line))
        {
            if (line.substr(0, 3) != "cpu")
            {
                break;  // 只读取CPU相关行
            }

            std::istringstream iss(line);
            std::string cpu_name;
            iss >> cpu_name;

            std::vector<unsigned long> times;
            unsigned long time;
            while (iss >> time)
            {
                times.push_back(time);
            }

            if (!times.empty())
            {
                cpu_times.push_back(times);
            }
        }

        return !cpu_times.empty();
    }

    bool ResourceMonitor::readProcMeminfo(unsigned long& total, unsigned long& available)
    {
        std::ifstream file("/proc/meminfo");
        if (!file.is_open())
        {
            return false;
        }

        total = available = 0;
        std::string line;
        bool found_total = false, found_available = false;

        while (std::getline(file, line) && (!found_total || !found_available))
        {
            if (line.find("MemTotal:") == 0)
            {
                std::istringstream iss(line);
                std::string name, unit;
                iss >> name >> total >> unit;
                found_total = true;
            }
            else if (line.find("MemAvailable:") == 0)
            {
                std::istringstream iss(line);
                std::string name, unit;
                iss >> name >> available >> unit;
                found_available = true;
            }
        }

        return found_total && found_available;
    }

    bool ResourceMonitor::isNvidiaGpuAvailable()
    {
        // 检查nvidia-smi命令是否可用
        FILE* pipe = popen("which nvidia-smi 2>/dev/null", "r");
        if (!pipe)
        {
            return false;
        }

        char buffer[128];
        bool found = false;
        if (fgets(buffer, sizeof(buffer), pipe) != nullptr)
        {
            found = true;
        }

        pclose(pipe);
        return found;
    }

    bool ResourceMonitor::getNvidiaGpuInfo(double& usage, unsigned long& vram_total, unsigned long& vram_used)
    {
        // 使用nvidia-smi获取GPU信息
        FILE* pipe = popen("nvidia-smi --query-gpu=utilization.gpu,memory.total,memory.used --format=csv,noheader,nounits 2>/dev/null", "r");
        if (!pipe)
        {
            return false;
        }

        char buffer[256];
        bool success = false;

        if (fgets(buffer, sizeof(buffer), pipe) != nullptr)
        {
            std::string line(buffer);
            auto tokens = Utils::split(line, ',');

            if (tokens.size() >= 3)
            {
                try
                {
                    usage = std::stod(Utils::trim(tokens[0]));
                    vram_total = std::stoul(Utils::trim(tokens[1]));
                    vram_used = std::stoul(Utils::trim(tokens[2]));
                    success = true;
                }
                catch (const std::exception&)
                {
                    success = false;
                }
            }
        }

        pclose(pipe);
        return success;
    }
}
