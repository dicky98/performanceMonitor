#pragma once

#include "Common.h"

namespace PerformanceMonitor 
{
    class ConfigManager 
    {
    public:
        ConfigManager();
        ~ConfigManager() = default;
        
        // 加载配置文件
        bool loadFromFile(const std::string& config_file);
        
        // 保存配置到文件
        bool saveToFile(const std::string& config_file) const;
        
        // 从命令行参数解析配置
        bool parseCommandLine(int argc, char* argv[]);
        
        // 获取和设置配置
        const MonitorConfig& getConfig() const { return config_; }
        void setConfig(const MonitorConfig& config) { config_ = config; }
        
        // 验证配置有效性
        bool validateConfig() const;
        
        // 打印配置信息
        void printConfig() const;
        
        // 打印帮助信息
        static void printHelp();
        
        // 获取默认配置
        static MonitorConfig getDefaultConfig();
        
    private:
        // 解析配置文件的各个段落
        bool parseThresholds(const std::string& line);
        bool parseLogging(const std::string& line);
        bool parseMonitoring(const std::string& line);
        bool parseAlerts(const std::string& line);
        
        // 解析键值对
        std::pair<std::string, std::string> parseKeyValue(const std::string& line);
        
        // 字符串转换函数
        bool stringToBool(const std::string& str);
        int stringToInt(const std::string& str);
        double stringToDouble(const std::string& str);
        
        // 验证各项配置
        bool validateThresholds() const;
        bool validateLogging() const;
        bool validateMonitoring() const;
        
        // 创建默认配置文件
        bool createDefaultConfigFile(const std::string& config_file) const;
        
        // 成员变量
        MonitorConfig config_;
        std::string config_file_path_;
        
        // 命令行选项结构
        struct CommandLineOptions 
        {
            std::string config_file;
            std::string log_file;
            std::map<std::string, double> thresholds;
            bool verbose = false;
            bool help = false;
            bool version = false;
            
            CommandLineOptions() = default;
        };
        
        // 解析命令行选项
        CommandLineOptions parseOptions(int argc, char* argv[]);
        
        // 应用命令行选项到配置
        void applyCommandLineOptions(const CommandLineOptions& options);
        
        // 常量定义
        static constexpr const char* DEFAULT_CONFIG_FILE = "config/monitor.conf";
        static constexpr const char* VERSION_STRING = "Performance Monitor v1.0.0";
    };
}
