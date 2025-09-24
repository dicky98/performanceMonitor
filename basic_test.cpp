#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <signal.h>
#include <atomic>

std::atomic<bool> g_running(true);

void signalHandler(int signal) 
{
    std::cout << "\n收到信号，正在退出..." << std::endl;
    g_running.store(false);
}

std::string getCurrentTimeString() 
{
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

double getCpuUsage() 
{
    static unsigned long prev_total = 0, prev_idle = 0;
    
    std::ifstream file("/proc/stat");
    if (!file.is_open()) return 0.0;
    
    std::string line;
    std::getline(file, line);
    
    std::istringstream iss(line);
    std::string cpu;
    unsigned long user, nice, system, idle, iowait, irq, softirq, steal;
    
    iss >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
    
    unsigned long total = user + nice + system + idle + iowait + irq + softirq + steal;
    unsigned long total_idle = idle + iowait;
    
    if (prev_total == 0) 
    {
        prev_total = total;
        prev_idle = total_idle;
        return 0.0;
    }
    
    unsigned long total_diff = total - prev_total;
    unsigned long idle_diff = total_idle - prev_idle;
    
    prev_total = total;
    prev_idle = total_idle;
    
    if (total_diff == 0) return 0.0;
    
    return 100.0 * (total_diff - idle_diff) / total_diff;
}

void getMemoryInfo(unsigned long& total, unsigned long& available, double& percent) 
{
    std::ifstream file("/proc/meminfo");
    if (!file.is_open()) 
    {
        total = available = 0;
        percent = 0.0;
        return;
    }
    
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
    
    if (found_total && found_available) 
    {
        unsigned long used = total - available;
        percent = total > 0 ? (100.0 * used / total) : 0.0;
    }
    else 
    {
        percent = 0.0;
    }
}

int main() 
{
    try 
    {
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);
        
        std::cout << "=== 基础系统资源监控测试 ===" << std::endl;
        std::cout << "按 Ctrl+C 停止监控" << std::endl;
        
        // 初始化CPU计算
        getCpuUsage();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        int count = 0;
        while (g_running.load() && count < 20) 
        {
            double cpu = getCpuUsage();
            unsigned long mem_total, mem_available;
            double mem_percent;
            
            getMemoryInfo(mem_total, mem_available, mem_percent);
            
            std::cout << "[" << getCurrentTimeString() << "] ";
            std::cout << "CPU: " << std::fixed << std::setprecision(1) << cpu << "% | ";
            std::cout << "内存: " << std::fixed << std::setprecision(1) << mem_percent << "% ";
            std::cout << "(" << ((mem_total - mem_available) / 1024) << "MB/" << (mem_total / 1024) << "MB)";
            std::cout << std::endl;
            
            std::this_thread::sleep_for(std::chrono::seconds(1));
            count++;
        }
        
        std::cout << "\n监控结束" << std::endl;
        return 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "异常: " << e.what() << std::endl;
        return 1;
    }
}
