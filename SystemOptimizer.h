#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <windows.h>

// Forward declarations
class SystemConfigManager;
class SecurityManager;

struct PowerPlanInfo {
    std::string guid;
    std::string name;
    bool isActive;
};

struct NVIDIASettings {
    std::unordered_map<std::string, DWORD> registrySettings;
    std::string profilePath;
};

struct MSIAfterburnerProfile {
    int profileId;
    std::string name;
    bool isGameProfile;
};

class SystemOptimizer {
public:
    SystemOptimizer(SystemConfigManager* systemConfig, SecurityManager* security);
    ~SystemOptimizer();

    // Main optimization
    bool ApplySystemOptimizations();
    bool ApplyGameModeSettings();
    bool RestoreDefaults();

    // Power management
    bool SetHighPerformancePlan();
    bool ImportPowerPlan(const std::string& filePath);
    bool ApplyCustomPowerPlan();
    PowerPlanInfo GetActivePowerPlan();

    // NVIDIA optimization
    bool ApplyNVIDIAProfile(const std::string& nipFilePath);
    bool OptimizeNVIDIASettings();
    bool RestoreNVIDIASettings();

    // MSI Afterburner
    bool SwitchToGameProfile();
    bool SwitchToDesktopProfile();
    bool ApplyMSIAfterburnerProfile(int profileId);

    // Driver optimization
    bool EnableMSIMode();
    bool OptimizeIRQAffinity();

    // Service management
    bool ManageServices(bool enableGameMode);

private:
    SystemConfigManager* systemConfigManager_;
    SecurityManager* securityManager_;

    std::string previousPowerPlanGUID_;
    std::unordered_map<std::string, DWORD> backupNVIDIASettings_;
    int currentMSIProfile_;
    bool gameModePowerPlanActive_;

    // Power plan helpers
    std::vector<PowerPlanInfo> EnumeratePowerPlans();
    bool SetActivePowerPlan(const std::string& guid);
    bool ExecutePowerCfgCommand(const std::string& command);

    // NVIDIA helpers
    bool ParseNIPFile(const std::string& filePath, NVIDIASettings& settings);
    bool ApplyNVIDIARegistrySettings(const NVIDIASettings& settings);
    bool BackupNVIDIASettings();

    // MSI Afterburner helpers
    bool IsMSIAfterburnerRunning();
    bool LoadMSIAfterburnerProfile(int profileId);

    // Registry operations
    bool SetNVIDIARegistryValue(const std::string& valueName, DWORD value);
    DWORD GetNVIDIARegistryValue(const std::string& valueName);
    
    // Service helpers
    bool StopService(const std::string& serviceName);
    bool StartService(const std::string& serviceName);
    bool IsServiceRunning(const std::string& serviceName);
};

