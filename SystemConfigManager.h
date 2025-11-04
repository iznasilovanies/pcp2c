#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct DriverSettings {
    bool msiModeEnabled;
    bool irqAffinityOptimized;
    std::unordered_map<std::string, std::string> customSettings;
};

struct PowerManagementSettings {
    bool highPerformanceEnabled;
    std::string powerPlanGUID;
    std::string customPowerPlanPath;
};

struct ServiceSettings {
    std::vector<std::string> servicesToDisable;
    std::vector<std::string> servicesToEnable;
};

struct SystemConfig;

class SystemConfigManager {
public:
    SystemConfigManager();
    ~SystemConfigManager();

    // Initialization
    bool Initialize();
    bool LoadConfig(const std::string& configPath);
    bool CreateDefaultConfig();

    // Configuration access
    SystemConfig GetSystemConfig();
    DriverSettings GetDriverSettings();
    PowerManagementSettings GetPowerSettings();
    ServiceSettings GetServiceSettings();

    // Process suspension
    std::vector<std::string> GetGlobalProcessesToSuspend() const;

    // Validation
    std::string GetConfigVersion() const { return version_; }

private:
    std::vector<std::string> globalProcessesToSuspend_;
    DriverSettings driverSettings_;
    PowerManagementSettings powerSettings_;
    ServiceSettings serviceSettings_;
    
    std::string version_;
    std::string configPath_;

    // Parsing methods
    bool ParseINI(const std::string& content);
    bool ParseProcessesToSuspend(const std::unordered_map<std::string, std::string>& values);
    bool ParseDriverSettings(const std::unordered_map<std::string, std::string>& values);
    bool ParsePowerManagement(const std::unordered_map<std::string, std::string>& values);
    bool ParseServiceSettings(const std::unordered_map<std::string, std::string>& values);

    // Helper methods
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> ParseINIFile(const std::string& content);
    bool StringToBool(const std::string& str);
};

