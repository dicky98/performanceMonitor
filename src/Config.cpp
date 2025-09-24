#include "Config.h"
#include "Logger.h"
#include <fstream>
#include <iostream>
#include <getopt.h>

namespace PerformanceMonitor 
{
    ConfigManager::ConfigManager() 
    {
        config_ = getDefaultConfig();
    }

    bool ConfigManager::loadFromFile(const std::string& config_file) 
    {
        config_file_path_ = config_file;
        
        if (!Utils::fileExists(config_file)) 
        {
            std::cout << "配置文件不存在，创建默认配置文件: " << config_file << std::endl;
            return createDefaultConfigFile(config_file);
        }
        
        std::ifstream file(config_file);
        if (!file.is_open()) 
        {
            std::cerr << "无法打开配置文件: " << config_file << std::endl;
            return false;
        }
        
        std::string line;
        std::string current_section;
        
        while (std::getline(file, line)) 
        {
            // 去除注释和空白
            size_t comment_pos = line.find('#');
            if (comment_pos != std::string::npos) 
            {
                line = line.substr(0, comment_pos);
            }
            
            line = Utils::trim(line);
            if (line.empty()) 
            {
                continue;
            }
            
            // 检查是否为段落标题
            if (line.front() == '[' && line.back() == ']') 
            {
                current_section = line.substr(1, line.length() - 2);
                continue;
            }
            
            // 解析配置项
            bool parsed = false;
            if (current_section == "thresholds") 
            {
                parsed = parseThresholds(line);
            }
            else if (current_section == "logging") 
            {
                parsed = parseLogging(line);
            }
            else if (current_section == "monitoring") 
            {
                parsed = parseMonitoring(line);
            }
            else if (current_section == "alerts") 
            {
                parsed = parseAlerts(line);
            }
            
            if (!parsed) 
            {
                std::cerr << "无法解析配置行: " << line << std::endl;
            }
        }
        
        return validateConfig();
    }

    bool ConfigManager::saveToFile(const std::string& config_file) const 
    {
        std::ofstream file(config_file);
        if (!file.is_open()) 
        {
            return false;
        }
        
        file << "# 系统资源监控配置文件\n";
        file << "# Performance Monitor Configuration File\n\n";
        
        file << "[thresholds]\n";
        file << "cpu=" << config_.cpu_threshold << "\n";
        file << "memory=" << config_.memory_threshold << "\n";
        file << "gpu=" << config_.gpu_threshold << "\n";
        file << "vram=" << config_.vram_threshold << "\n\n";
        
        file << "[logging]\n";
        file << "log_file=" << config_.log_file << "\n";
        file << "console_output=" << (config_.console_output ? "true" : "false") << "\n";
        file << "log_level=" << config_.log_level << "\n";
        file << "max_log_size=" << config_.max_log_size_mb << "\n";
        file << "max_log_files=" << config_.max_log_files << "\n\n";
        
        file << "[monitoring]\n";
        file << "interval=" << config_.monitor_interval_ms << "\n";
        file << "enable_gpu=" << (config_.enable_gpu ? "true" : "false") << "\n";
        file << "enable_per_core_cpu=" << (config_.enable_per_core_cpu ? "true" : "false") << "\n";
        file << "top_processes_count=" << config_.top_processes_count << "\n\n";
        
        file << "[alerts]\n";
        file << "enable_email=" << (config_.enable_email ? "true" : "false") << "\n";
        file << "email_address=" << config_.email_address << "\n";
        file << "alert_cooldown=" << config_.alert_cooldown_seconds << "\n";
        
        return true;
    }

    bool ConfigManager::parseCommandLine(int argc, char* argv[]) 
    {
        CommandLineOptions options = parseOptions(argc, argv);
        
        if (options.help) 
        {
            printHelp();
            return false;
        }
        
        if (options.version) 
        {
            std::cout << VERSION_STRING << std::endl;
            return false;
        }
        
        // 首先加载配置文件
        if (!options.config_file.empty()) 
        {
            if (!loadFromFile(options.config_file)) 
            {
                std::cerr << "加载配置文件失败: " << options.config_file << std::endl;
                return false;
            }
        }
        else 
        {
            // 尝试加载默认配置文件
            if (Utils::fileExists(DEFAULT_CONFIG_FILE)) 
            {
                loadFromFile(DEFAULT_CONFIG_FILE);
            }
        }
        
        // 应用命令行选项
        applyCommandLineOptions(options);
        
        return validateConfig();
    }

    bool ConfigManager::validateConfig() const 
    {
        return validateThresholds() && validateLogging() && validateMonitoring();
    }

    void ConfigManager::printConfig() const 
    {
        std::cout << "当前配置:\n";
        std::cout << "阈值设置:\n";
        std::cout << "  CPU: " << config_.cpu_threshold << "%\n";
        std::cout << "  内存: " << config_.memory_threshold << "%\n";
        std::cout << "  GPU: " << config_.gpu_threshold << "%\n";
        std::cout << "  显存: " << config_.vram_threshold << "%\n";
        
        std::cout << "监控设置:\n";
        std::cout << "  监控间隔: " << config_.monitor_interval_ms << "ms\n";
        std::cout << "  GPU监控: " << (config_.enable_gpu ? "启用" : "禁用") << "\n";
        std::cout << "  各核心CPU监控: " << (config_.enable_per_core_cpu ? "启用" : "禁用") << "\n";
        std::cout << "  进程数量: " << config_.top_processes_count << "\n";
        
        std::cout << "日志设置:\n";
        std::cout << "  日志文件: " << config_.log_file << "\n";
        std::cout << "  控制台输出: " << (config_.console_output ? "启用" : "禁用") << "\n";
        std::cout << "  日志级别: " << config_.log_level << "\n";
        std::cout << "  最大文件大小: " << config_.max_log_size_mb << "MB\n";
        std::cout << "  保留文件数: " << config_.max_log_files << "\n";
        
        std::cout << "告警设置:\n";
        std::cout << "  邮件告警: " << (config_.enable_email ? "启用" : "禁用") << "\n";
        std::cout << "  告警冷却: " << config_.alert_cooldown_seconds << "秒\n";
    }

    void ConfigManager::printHelp() 
    {
        std::cout << "系统资源监控程序 - Performance Monitor\n\n";
        std::cout << "用法: PerformanceMonitor [选项]\n\n";
        std::cout << "选项:\n";
        std::cout << "  -c, --config <file>           指定配置文件路径\n";
        std::cout << "  -t, --threshold <type>=<val>  设置阈值 (cpu, memory, gpu, vram)\n";
        std::cout << "  -l, --log-file <file>         指定日志文件路径\n";
        std::cout << "  -i, --interval <ms>           设置监控间隔(毫秒)\n";
        std::cout << "  -v, --verbose                 详细输出模式\n";
        std::cout << "  -h, --help                    显示此帮助信息\n";
        std::cout << "      --version                 显示版本信息\n\n";
        std::cout << "阈值设置示例:\n";
        std::cout << "  --threshold cpu=85            设置CPU阈值为85%\n";
        std::cout << "  --threshold memory=90         设置内存阈值为90%\n";
        std::cout << "  --threshold gpu=80            设置GPU阈值为80%\n";
        std::cout << "  --threshold vram=85           设置显存阈值为85%\n\n";
        std::cout << "示例:\n";
        std::cout << "  PerformanceMonitor --config /etc/monitor.conf\n";
        std::cout << "  PerformanceMonitor --threshold cpu=90 --threshold memory=95\n";
        std::cout << "  PerformanceMonitor --log-file /var/log/monitor.log --verbose\n";
    }

    MonitorConfig ConfigManager::getDefaultConfig()
    {
        MonitorConfig config;
        // 默认值已在结构体定义中设置
        return config;
    }

    bool ConfigManager::parseThresholds(const std::string& line)
    {
        auto kv = parseKeyValue(line);
        if (kv.first.empty())
        {
            return false;
        }

        try
        {
            double value = stringToDouble(kv.second);

            if (kv.first == "cpu")
            {
                config_.cpu_threshold = value;
            }
            else if (kv.first == "memory")
            {
                config_.memory_threshold = value;
            }
            else if (kv.first == "gpu")
            {
                config_.gpu_threshold = value;
            }
            else if (kv.first == "vram")
            {
                config_.vram_threshold = value;
            }
            else
            {
                return false;
            }

            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    bool ConfigManager::parseLogging(const std::string& line)
    {
        auto kv = parseKeyValue(line);
        if (kv.first.empty())
        {
            return false;
        }

        try
        {
            if (kv.first == "log_file")
            {
                config_.log_file = kv.second;
            }
            else if (kv.first == "console_output")
            {
                config_.console_output = stringToBool(kv.second);
            }
            else if (kv.first == "log_level")
            {
                config_.log_level = kv.second;
            }
            else if (kv.first == "max_log_size")
            {
                config_.max_log_size_mb = stringToInt(kv.second);
            }
            else if (kv.first == "max_log_files")
            {
                config_.max_log_files = stringToInt(kv.second);
            }
            else
            {
                return false;
            }

            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    bool ConfigManager::parseMonitoring(const std::string& line)
    {
        auto kv = parseKeyValue(line);
        if (kv.first.empty())
        {
            return false;
        }

        try
        {
            if (kv.first == "interval")
            {
                config_.monitor_interval_ms = stringToInt(kv.second);
            }
            else if (kv.first == "enable_gpu")
            {
                config_.enable_gpu = stringToBool(kv.second);
            }
            else if (kv.first == "enable_per_core_cpu")
            {
                config_.enable_per_core_cpu = stringToBool(kv.second);
            }
            else if (kv.first == "top_processes_count")
            {
                config_.top_processes_count = stringToInt(kv.second);
            }
            else
            {
                return false;
            }

            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    bool ConfigManager::parseAlerts(const std::string& line)
    {
        auto kv = parseKeyValue(line);
        if (kv.first.empty())
        {
            return false;
        }

        try
        {
            if (kv.first == "enable_email")
            {
                config_.enable_email = stringToBool(kv.second);
            }
            else if (kv.first == "email_address")
            {
                config_.email_address = kv.second;
            }
            else if (kv.first == "alert_cooldown")
            {
                config_.alert_cooldown_seconds = stringToInt(kv.second);
            }
            else
            {
                return false;
            }

            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    std::pair<std::string, std::string> ConfigManager::parseKeyValue(const std::string& line)
    {
        size_t eq_pos = line.find('=');
        if (eq_pos == std::string::npos)
        {
            return std::make_pair("", "");
        }

        std::string key = Utils::trim(line.substr(0, eq_pos));
        std::string value = Utils::trim(line.substr(eq_pos + 1));

        return std::make_pair(key, value);
    }

    bool ConfigManager::stringToBool(const std::string& str)
    {
        std::string lower_str = str;
        std::transform(lower_str.begin(), lower_str.end(), lower_str.begin(), ::tolower);
        return lower_str == "true" || lower_str == "1" || lower_str == "yes" || lower_str == "on";
    }

    int ConfigManager::stringToInt(const std::string& str)
    {
        return std::stoi(str);
    }

    double ConfigManager::stringToDouble(const std::string& str)
    {
        return std::stod(str);
    }

    bool ConfigManager::validateThresholds() const
    {
        return config_.cpu_threshold >= 0 && config_.cpu_threshold <= 100 &&
               config_.memory_threshold >= 0 && config_.memory_threshold <= 100 &&
               config_.gpu_threshold >= 0 && config_.gpu_threshold <= 100 &&
               config_.vram_threshold >= 0 && config_.vram_threshold <= 100;
    }

    bool ConfigManager::validateLogging() const
    {
        return !config_.log_file.empty() &&
               config_.max_log_size_mb > 0 &&
               config_.max_log_files > 0;
    }

    bool ConfigManager::validateMonitoring() const
    {
        return config_.monitor_interval_ms > 0 &&
               config_.top_processes_count > 0 &&
               config_.alert_cooldown_seconds >= 0;
    }

    bool ConfigManager::createDefaultConfigFile(const std::string& config_file) const
    {
        return saveToFile(config_file);
    }

    ConfigManager::CommandLineOptions ConfigManager::parseOptions(int argc, char* argv[])
    {
        CommandLineOptions options;

        static struct option long_options[] =
        {
            {"config",     required_argument, 0, 'c'},
            {"threshold",  required_argument, 0, 't'},
            {"log-file",   required_argument, 0, 'l'},
            {"interval",   required_argument, 0, 'i'},
            {"verbose",    no_argument,       0, 'v'},
            {"help",       no_argument,       0, 'h'},
            {"version",    no_argument,       0, 0},
            {0, 0, 0, 0}
        };

        int option_index = 0;
        int c;

        while ((c = getopt_long(argc, argv, "c:t:l:i:vh", long_options, &option_index)) != -1)
        {
            switch (c)
            {
                case 'c':
                    options.config_file = optarg;
                    break;

                case 't':
                {
                    std::string threshold_str(optarg);
                    size_t eq_pos = threshold_str.find('=');
                    if (eq_pos != std::string::npos)
                    {
                        std::string type = threshold_str.substr(0, eq_pos);
                        double value = std::stod(threshold_str.substr(eq_pos + 1));
                        options.thresholds[type] = value;
                    }
                    break;
                }

                case 'l':
                    options.log_file = optarg;
                    break;

                case 'i':
                    // 间隔设置将在applyCommandLineOptions中处理
                    break;

                case 'v':
                    options.verbose = true;
                    break;

                case 'h':
                    options.help = true;
                    break;

                case 0:
                    if (option_index == 6) // --version
                    {
                        options.version = true;
                    }
                    break;

                default:
                    options.help = true;
                    break;
            }
        }

        return options;
    }

    void ConfigManager::applyCommandLineOptions(const CommandLineOptions& options)
    {
        if (!options.log_file.empty())
        {
            config_.log_file = options.log_file;
        }

        if (options.verbose)
        {
            config_.log_level = "debug";
            config_.console_output = true;
        }

        // 应用阈值设置
        for (const auto& threshold : options.thresholds)
        {
            if (threshold.first == "cpu")
            {
                config_.cpu_threshold = threshold.second;
            }
            else if (threshold.first == "memory")
            {
                config_.memory_threshold = threshold.second;
            }
            else if (threshold.first == "gpu")
            {
                config_.gpu_threshold = threshold.second;
            }
            else if (threshold.first == "vram")
            {
                config_.vram_threshold = threshold.second;
            }
        }
    }
}
