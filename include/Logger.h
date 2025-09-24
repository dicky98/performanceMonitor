#pragma once

#include "Common.h"
#include <fstream>
#include <mutex>

namespace PerformanceMonitor 
{
    // 日志级别枚举
    enum class LogLevel 
    {
        DEBUG = 0,
        INFO = 1,
        WARNING = 2,
        ERROR = 3
    };

    class Logger 
    {
    public:
        // 单例模式
        static Logger& getInstance();
        
        // 禁用拷贝构造和赋值
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;
        
        // 初始化日志系统
        bool initialize(const std::string& log_file, 
                       bool console_output = true,
                       LogLevel level = LogLevel::INFO,
                       int max_file_size_mb = 100,
                       int max_files = 5);
        
        // 关闭日志系统
        void shutdown();
        
        // 日志输出函数
        void debug(const std::string& message);
        void info(const std::string& message);
        void warning(const std::string& message);
        void error(const std::string& message);
        
        // 格式化日志输出
        template<typename... Args>
        void debug(const std::string& format, Args... args) 
        {
            log(LogLevel::DEBUG, formatString(format, args...));
        }
        
        template<typename... Args>
        void info(const std::string& format, Args... args) 
        {
            log(LogLevel::INFO, formatString(format, args...));
        }
        
        template<typename... Args>
        void warning(const std::string& format, Args... args) 
        {
            log(LogLevel::WARNING, formatString(format, args...));
        }
        
        template<typename... Args>
        void error(const std::string& format, Args... args) 
        {
            log(LogLevel::ERROR, formatString(format, args...));
        }
        
        // 记录告警信息
        void logAlert(const AlertInfo& alert);
        
        // 记录系统资源信息
        void logResourceInfo(const SystemResourceInfo& info);
        
        // 设置日志级别
        void setLogLevel(LogLevel level) { current_level_ = level; }
        LogLevel getLogLevel() const { return current_level_; }
        
        // 设置控制台输出
        void setConsoleOutput(bool enable) { console_output_ = enable; }
        bool getConsoleOutput() const { return console_output_; }
        
    private:
        Logger() = default;
        ~Logger();
        
        // 核心日志函数
        void log(LogLevel level, const std::string& message);
        
        // 格式化字符串
        template<typename... Args>
        std::string formatString(const std::string& format, Args... args) 
        {
            size_t size = std::snprintf(nullptr, 0, format.c_str(), args...) + 1;
            std::unique_ptr<char[]> buf(new char[size]);
            std::snprintf(buf.get(), size, format.c_str(), args...);
            return std::string(buf.get(), buf.get() + size - 1);
        }
        
        // 日志级别转字符串
        std::string logLevelToString(LogLevel level);
        
        // 字符串转日志级别
        LogLevel stringToLogLevel(const std::string& level_str);
        
        // 检查并轮转日志文件
        void rotateLogFile();
        
        // 获取日志文件大小
        long getFileSize(const std::string& filename);
        
        // 创建日志目录
        bool createLogDirectory();
        
        // 成员变量
        std::string log_file_path_;
        std::ofstream log_file_;
        bool console_output_ = true;
        LogLevel current_level_ = LogLevel::INFO;
        int max_file_size_mb_ = 100;
        int max_files_ = 5;
        bool initialized_ = false;
        
        // 互斥锁
        std::mutex log_mutex_;
    };
    
    // 便捷宏定义
    #define LOG_DEBUG(msg) Logger::getInstance().debug(msg)
    #define LOG_INFO(msg) Logger::getInstance().info(msg)
    #define LOG_WARNING(msg) Logger::getInstance().warning(msg)
    #define LOG_ERROR(msg) Logger::getInstance().error(msg)
    
    #define LOG_DEBUG_F(fmt, ...) Logger::getInstance().debug(fmt, __VA_ARGS__)
    #define LOG_INFO_F(fmt, ...) Logger::getInstance().info(fmt, __VA_ARGS__)
    #define LOG_WARNING_F(fmt, ...) Logger::getInstance().warning(fmt, __VA_ARGS__)
    #define LOG_ERROR_F(fmt, ...) Logger::getInstance().error(fmt, __VA_ARGS__)
}
