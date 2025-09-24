#include "Logger.h"
#include <iostream>
#include <cstdio>
#include <sys/stat.h>
#include <libgen.h>
#include <cstring>

namespace PerformanceMonitor 
{
    Logger& Logger::getInstance() 
    {
        static Logger instance;
        return instance;
    }

    Logger::~Logger() 
    {
        shutdown();
    }

    bool Logger::initialize(const std::string& log_file, 
                           bool console_output,
                           LogLevel level,
                           int max_file_size_mb,
                           int max_files) 
    {
        std::lock_guard<std::mutex> lock(log_mutex_);
        
        if (initialized_) 
        {
            shutdown();
        }
        
        log_file_path_ = log_file;
        console_output_ = console_output;
        current_level_ = level;
        max_file_size_mb_ = max_file_size_mb;
        max_files_ = max_files;
        
        // 创建日志目录
        if (!createLogDirectory()) 
        {
            std::cerr << "无法创建日志目录: " << log_file_path_ << std::endl;
            return false;
        }
        
        // 打开日志文件
        log_file_.open(log_file_path_, std::ios::app);
        if (!log_file_.is_open()) 
        {
            std::cerr << "无法打开日志文件: " << log_file_path_ << std::endl;
            return false;
        }
        
        initialized_ = true;
        
        // 记录初始化信息
        info("日志系统初始化成功");
        info("日志文件: " + log_file_path_);
        info("日志级别: " + logLevelToString(current_level_));
        info("控制台输出: " + std::string(console_output_ ? "启用" : "禁用"));
        
        return true;
    }

    void Logger::shutdown() 
    {
        std::lock_guard<std::mutex> lock(log_mutex_);
        
        if (initialized_) 
        {
            info("日志系统关闭");
            
            if (log_file_.is_open()) 
            {
                log_file_.close();
            }
            
            initialized_ = false;
        }
    }

    void Logger::debug(const std::string& message) 
    {
        log(LogLevel::DEBUG, message);
    }

    void Logger::info(const std::string& message) 
    {
        log(LogLevel::INFO, message);
    }

    void Logger::warning(const std::string& message) 
    {
        log(LogLevel::WARNING, message);
    }

    void Logger::error(const std::string& message) 
    {
        log(LogLevel::ERROR, message);
    }

    void Logger::logAlert(const AlertInfo& alert) 
    {
        std::ostringstream oss;
        oss << Utils::resourceTypeToString(alert.resource_type) 
            << "使用率超过阈值: " << std::fixed << std::setprecision(1) 
            << alert.current_value << "% (阈值: " << alert.threshold << "%)";
        
        warning(oss.str());
        
        // 记录占用最高的进程
        if (!alert.top_processes.empty()) 
        {
            info("占用最高的进程:");
            for (size_t i = 0; i < alert.top_processes.size(); ++i) 
            {
                const auto& proc = alert.top_processes[i];
                std::ostringstream proc_oss;
                proc_oss << "  " << (i + 1) << ". " << proc.name 
                         << " (PID: " << proc.pid << ")";
                
                if (alert.resource_type == ResourceType::CPU) 
                {
                    proc_oss << " - CPU: " << std::fixed << std::setprecision(1) 
                             << proc.cpu_usage << "%";
                }
                else if (alert.resource_type == ResourceType::MEMORY) 
                {
                    proc_oss << " - 内存: " << std::fixed << std::setprecision(1) 
                             << proc.memory_usage << "MB (" << proc.memory_percent << "%)";
                }
                
                info(proc_oss.str());
            }
        }
    }

    void Logger::logResourceInfo(const SystemResourceInfo& info) 
    {
        std::ostringstream oss;
        oss << "系统资源状态 - ";
        oss << "CPU: " << std::fixed << std::setprecision(1) << info.cpu_usage_total << "%, ";
        oss << "内存: " << std::fixed << std::setprecision(1) << info.memory_percent << "% ";
        oss << "(" << (info.memory_used / 1024) << "MB/" << (info.memory_total / 1024) << "MB)";
        
        if (info.gpu_available) 
        {
            oss << ", GPU: " << std::fixed << std::setprecision(1) << info.gpu_usage << "%";
            oss << ", 显存: " << std::fixed << std::setprecision(1) << info.vram_percent << "% ";
            oss << "(" << info.vram_used << "MB/" << info.vram_total << "MB)";
        }
        
        debug(oss.str());
    }

    void Logger::log(LogLevel level, const std::string& message) 
    {
        if (level < current_level_) 
        {
            return;
        }
        
        std::lock_guard<std::mutex> lock(log_mutex_);
        
        if (!initialized_) 
        {
            return;
        }
        
        // 检查是否需要轮转日志文件
        rotateLogFile();
        
        // 格式化日志消息
        std::string timestamp = Utils::getCurrentTimeString();
        std::string level_str = logLevelToString(level);
        std::string formatted_message = "[" + timestamp + "] " + level_str + ": " + message;
        
        // 输出到文件
        if (log_file_.is_open()) 
        {
            log_file_ << formatted_message << std::endl;
            log_file_.flush();
        }
        
        // 输出到控制台
        if (console_output_) 
        {
            if (level >= LogLevel::WARNING) 
            {
                std::cerr << formatted_message << std::endl;
            }
            else 
            {
                std::cout << formatted_message << std::endl;
            }
        }
    }

    std::string Logger::logLevelToString(LogLevel level) 
    {
        switch (level) 
        {
            case LogLevel::DEBUG:   return "DEBUG";
            case LogLevel::INFO:    return "INFO";
            case LogLevel::WARNING: return "WARNING";
            case LogLevel::ERROR:   return "ERROR";
            default:                return "UNKNOWN";
        }
    }

    LogLevel Logger::stringToLogLevel(const std::string& level_str) 
    {
        std::string lower_str = level_str;
        std::transform(lower_str.begin(), lower_str.end(), lower_str.begin(), ::tolower);
        
        if (lower_str == "debug") return LogLevel::DEBUG;
        if (lower_str == "info") return LogLevel::INFO;
        if (lower_str == "warning" || lower_str == "warn") return LogLevel::WARNING;
        if (lower_str == "error") return LogLevel::ERROR;
        
        return LogLevel::INFO;  // 默认级别
    }

    void Logger::rotateLogFile() 
    {
        if (!log_file_.is_open()) 
        {
            return;
        }
        
        long file_size = getFileSize(log_file_path_);
        long max_size = static_cast<long>(max_file_size_mb_) * 1024 * 1024;
        
        if (file_size < max_size) 
        {
            return;
        }
        
        // 关闭当前文件
        log_file_.close();
        
        // 轮转日志文件
        for (int i = max_files_ - 1; i > 0; --i) 
        {
            std::string old_file = log_file_path_ + "." + std::to_string(i);
            std::string new_file = log_file_path_ + "." + std::to_string(i + 1);
            
            if (Utils::fileExists(old_file)) 
            {
                if (i == max_files_ - 1) 
                {
                    // 删除最老的文件
                    std::remove(old_file.c_str());
                }
                else 
                {
                    std::rename(old_file.c_str(), new_file.c_str());
                }
            }
        }
        
        // 重命名当前文件
        std::string backup_file = log_file_path_ + ".1";
        std::rename(log_file_path_.c_str(), backup_file.c_str());
        
        // 重新打开日志文件
        log_file_.open(log_file_path_, std::ios::app);
    }

    long Logger::getFileSize(const std::string& filename) 
    {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open()) 
        {
            return 0;
        }
        return file.tellg();
    }

    bool Logger::createLogDirectory()
    {
        // 获取日志文件的目录路径
        char* path_copy = new char[log_file_path_.length() + 1];
        std::strcpy(path_copy, log_file_path_.c_str());

        char* dir_path = dirname(path_copy);

        // 检查目录是否存在
        struct stat st;
        bool exists = (stat(dir_path, &st) == 0 && S_ISDIR(st.st_mode));

        if (!exists)
        {
            // 创建目录（递归创建）
            std::string dir_str(dir_path);
            std::string command = "mkdir -p " + dir_str;
            int result = system(command.c_str());
            delete[] path_copy;
            return result == 0;
        }

        delete[] path_copy;
        return true;
    }
}
