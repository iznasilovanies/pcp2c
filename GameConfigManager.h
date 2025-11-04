#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct GameThreadConfig {
    std::string threadName;
    std::string priority;      // high, highest, above_normal, normal, etc.
    std::string affinity;      // auto, ecores, ccd1, ccd2, [auto], {auto}
    bool autoDetect;
};

struct CPUConfiguration {
    std::vector<int> occupiedAffinityCores;
    std::vector<int> occupiedIdealProcessorCores;
    std::vector<int> occupiedWeakAffinityCores;
};

struct GameProfileConfig {
    std::string gameName;
    std::string processName;
    std::vector<GameThreadConfig> threadConfigs;
    std::vector<std::string> processesToSuspend;
    bool autoDetectionEnabled;
};

class GameConfigManager {
public:
    GameConfigManager();
    ~GameConfigManager();

    // Initialization
    bool Initialize();
    bool LoadConfig(const std::string& configPath);
    bool CreateDefaultConfig();

    // Configuration access
    GameConfig GetGameConfig(const std::string& gameName);
    GameProfileConfig GetGameProfile(const std::string& gameName);
    CPUConfiguration GetCPUConfiguration();

    // Game profiles
    std::vector<std::string> GetSupportedGames() const;
    bool HasProfile(const std::string& gameName) const;
    
    // Process suspension
    std::vector<std::string> GetProcessesToSuspend() const;
    std::vector<std::string> GetProcessesToSuspendForGame(const std::string& gameName) const;

    // Validation
    bool IsAutoDetectionEnabled() const { return autoDetectionEnabled_; }
    std::string GetConfigVersion() const { return version_; }

private:
    std::unordered_map<std::string, GameProfileConfig> gameProfiles_;
    CPUConfiguration cpuConfig_;
    std::vector<std::string> globalProcessesToSuspend_;
    
    bool autoDetectionEnabled_;
    std::string version_;
    std::string configPath_;

    // Parsing methods
    bool ParseINI(const std::string& content);
    bool ParseSystemSection(const std::string& section, const std::unordered_map<std::string, std::string>& values);
    bool ParseCPUConfiguration(const std::unordered_map<std::string, std::string>& values);
    bool ParseGameSection(const std::string& gameName, const std::unordered_map<std::string, std::string>& values);
    bool ParseProcessSuspension(const std::unordered_map<std::string, std::string>& values);
    
    // Helper methods
    std::vector<int> ParseCoreList(const std::string& coreList);
    GameThreadConfig ParseThreadDesc(const std::string& threadDesc);
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> ParseINIFile(const std::string& content);
};

