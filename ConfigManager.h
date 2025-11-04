#pragma once

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>

// Forward declarations
class GameConfigManager;
class SystemConfigManager;

struct GameConfig {
    std::string name;
    std::unordered_map<std::string, std::string> threadSettings;
    std::vector<std::string> processesToSuspend;
    std::string affinityMask;
    int priority;
};

struct SystemConfig {
    bool msiModeEnabled;
    bool irqAffinityOptimized;
    bool highPerformancePowerPlan;
    std::vector<std::string> processesToSuspend;
    std::unordered_map<std::string, std::string> driverSettings;
};

class ConfigManager {
public:
    ConfigManager();
    ~ConfigManager();

    // Load/Save operations
    bool LoadAllConfigs();
    bool SaveConfig(const std::string& configType, const std::string& content);
    bool ReloadConfigs();

    // Configuration access
    GameConfig GetGameConfig(const std::string& gameName);
    SystemConfig GetSystemConfig();
    
    // Auto-optimize config
    bool LoadAutoOptimizeConfig();
    bool SaveAutoOptimizeConfig(const std::string& content);
    bool HasAutoOptimizeConfig() const;

    // File paths
    std::string GetGamePrioritiesPath() const { return "game_priorities.cfg"; }
    std::string GetSystemPrioritiesPath() const { return "system_priorities.cfg"; }
    std::string GetAutoOptimizePath() const { return "SecretTweakGameMode.cfg"; }
    std::string GetUserSettingsPath() const { return "UserSettings.cfg"; }

    // Validation
    bool ValidateConfig(const std::string& configPath);

private:
    std::unique_ptr<GameConfigManager> gameConfigManager_;
    std::unique_ptr<SystemConfigManager> systemConfigManager_;
    
    bool hasAutoOptimizeConfig_;
    std::string autoOptimizeContent_;

    // Helper methods
    bool FileExists(const std::string& path);
    std::string ReadFile(const std::string& path);
    bool WriteFile(const std::string& path, const std::string& content);
};

