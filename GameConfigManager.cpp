#include "GameConfigManager.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

GameConfigManager::GameConfigManager()
    : autoDetectionEnabled_(true)
    , version_("1.0")
{
}

GameConfigManager::~GameConfigManager() = default;

bool GameConfigManager::Initialize() {
    std::cout << "[GameConfigManager] Initializing..." << std::endl;
    return true;
}

bool GameConfigManager::LoadConfig(const std::string& configPath) {
    std::cout << "[GameConfigManager] Loading config from: " << configPath << std::endl;
    
    configPath_ = configPath;
    
    std::ifstream file(configPath);
    if (!file.is_open()) {
        std::cerr << "[GameConfigManager] Failed to open config file" << std::endl;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return ParseINI(buffer.str());
}

bool GameConfigManager::CreateDefaultConfig() {
    std::cout << "[GameConfigManager] Creating default game_priorities.cfg..." << std::endl;

    std::ofstream file("game_priorities.cfg");
    if (!file.is_open()) {
        std::cerr << "[GameConfigManager] Failed to create default config" << std::endl;
        return false;
    }

    // Write default configuration
    file << "[System]\n";
    file << "version=1.0\n";
    file << "autodetection=enabled\n\n";

    file << "[CPU_Configuration]\n";
    file << "occupied_affinity_cores=6,10,14\n";
    file << "occupied_ideal_processor_cores=6,10,14\n";
    file << "occupied_weak_affinity_cores=8,2,4\n\n";

    // Example game profiles
    file << "[FortniteClient-Win64-Shipping.exe]\n";
    file << "threaddesc:GameThread=priority=high,affinity=auto\n";
    file << "threaddesc:RenderThread=priority=highest,affinity=ccd1\n";
    file << "threaddesc:RHIThread=priority=above_normal,affinity=ccd1\n";
    file << "threaddesc:WindowsRawInputThread=priority=highest,affinity=ccd1\n\n";

    file << "[csgo.exe]\n";
    file << "threaddesc:GameThread=priority=highest,affinity=ccd1\n";
    file << "threaddesc:RenderThread=priority=highest,affinity=ccd1\n";
    file << "threaddesc:WindowsRawInputThread=priority=highest,affinity=ccd1\n\n";

    file << "[valorant.exe]\n";
    file << "threaddesc:GameThread=priority=highest,affinity=auto\n";
    file << "threaddesc:RenderThread=priority=highest,affinity=auto\n\n";

    file << "[Process_Suspension]\n";
    file << "Everything64.exe=suspend\n";
    file << "PowerToys.exe=suspend\n";
    file << "Dropbox.exe=suspend\n";
    file << "OneDrive.exe=suspend\n";
    file << "Discord.exe=suspend\n";
    file << "Spotify.exe=suspend\n";

    file.close();

    std::cout << "[GameConfigManager] Default config created successfully" << std::endl;
    return true;
}

GameConfig GameConfigManager::GetGameConfig(const std::string& gameName) {
    GameConfig config;
    config.name = gameName;

    // Check if we have a profile for this game
    if (gameProfiles_.find(gameName) != gameProfiles_.end()) {
        const auto& profile = gameProfiles_[gameName];
        
        // Convert thread configs to simple settings map
        for (const auto& threadConfig : profile.threadConfigs) {
            std::string key = threadConfig.threadName;
            std::string value = "priority=" + threadConfig.priority + ",affinity=" + threadConfig.affinity;
            config.threadSettings[key] = value;
        }

        config.processesToSuspend = profile.processesToSuspend;
        config.affinityMask = "auto"; // Default
        config.priority = 2; // High priority default
    } else {
        // Use default settings
        config.affinityMask = "auto";
        config.priority = 1; // Normal priority
        config.processesToSuspend = globalProcessesToSuspend_;
    }

    return config;
}

GameProfileConfig GameConfigManager::GetGameProfile(const std::string& gameName) {
    if (gameProfiles_.find(gameName) != gameProfiles_.end()) {
        return gameProfiles_[gameName];
    }
    
    // Return empty profile
    GameProfileConfig emptyProfile;
    emptyProfile.gameName = gameName;
    emptyProfile.autoDetectionEnabled = autoDetectionEnabled_;
    emptyProfile.processesToSuspend = globalProcessesToSuspend_;
    return emptyProfile;
}

CPUConfiguration GameConfigManager::GetCPUConfiguration() {
    return cpuConfig_;
}

std::vector<std::string> GameConfigManager::GetSupportedGames() const {
    std::vector<std::string> games;
    for (const auto& pair : gameProfiles_) {
        games.push_back(pair.first);
    }
    return games;
}

bool GameConfigManager::HasProfile(const std::string& gameName) const {
    return gameProfiles_.find(gameName) != gameProfiles_.end();
}

std::vector<std::string> GameConfigManager::GetProcessesToSuspend() const {
    return globalProcessesToSuspend_;
}

std::vector<std::string> GameConfigManager::GetProcessesToSuspendForGame(const std::string& gameName) const {
    if (gameProfiles_.find(gameName) != gameProfiles_.end()) {
        return gameProfiles_.at(gameName).processesToSuspend;
    }
    return globalProcessesToSuspend_;
}

bool GameConfigManager::ParseINI(const std::string& content) {
    auto sections = ParseINIFile(content);

    // Parse [System] section
    if (sections.find("System") != sections.end()) {
        ParseSystemSection("System", sections["System"]);
    }

    // Parse [CPU_Configuration] section
    if (sections.find("CPU_Configuration") != sections.end()) {
        ParseCPUConfiguration(sections["CPU_Configuration"]);
    }

    // Parse [Process_Suspension] section
    if (sections.find("Process_Suspension") != sections.end()) {
        ParseProcessSuspension(sections["Process_Suspension"]);
    }

    // Parse game-specific sections
    for (const auto& section : sections) {
        const std::string& sectionName = section.first;
        
        // Skip known system sections
        if (sectionName == "System" || sectionName == "CPU_Configuration" || 
            sectionName == "Process_Suspension") {
            continue;
        }

        // This is a game section
        ParseGameSection(sectionName, section.second);
    }

    return true;
}

bool GameConfigManager::ParseSystemSection(const std::string& section, 
    const std::unordered_map<std::string, std::string>& values) {
    
    if (values.find("version") != values.end()) {
        version_ = values.at("version");
    }

    if (values.find("autodetection") != values.end()) {
        autoDetectionEnabled_ = (values.at("autodetection") == "enabled");
    }

    return true;
}

bool GameConfigManager::ParseCPUConfiguration(const std::unordered_map<std::string, std::string>& values) {
    if (values.find("occupied_affinity_cores") != values.end()) {
        cpuConfig_.occupiedAffinityCores = ParseCoreList(values.at("occupied_affinity_cores"));
    }

    if (values.find("occupied_ideal_processor_cores") != values.end()) {
        cpuConfig_.occupiedIdealProcessorCores = ParseCoreList(values.at("occupied_ideal_processor_cores"));
    }

    if (values.find("occupied_weak_affinity_cores") != values.end()) {
        cpuConfig_.occupiedWeakAffinityCores = ParseCoreList(values.at("occupied_weak_affinity_cores"));
    }

    return true;
}

bool GameConfigManager::ParseGameSection(const std::string& gameName, 
    const std::unordered_map<std::string, std::string>& values) {
    
    GameProfileConfig profile;
    profile.gameName = gameName;
    profile.processName = gameName;
    profile.autoDetectionEnabled = autoDetectionEnabled_;

    // Parse thread descriptions
    for (const auto& pair : values) {
        const std::string& key = pair.first;
        const std::string& value = pair.second;

        if (key.find("threaddesc:") == 0) {
            // Extract thread name
            std::string threadName = key.substr(11); // Skip "threaddesc:"
            GameThreadConfig threadConfig = ParseThreadDesc(value);
            threadConfig.threadName = threadName;
            profile.threadConfigs.push_back(threadConfig);
        }
    }

    // Add global suspension list
    profile.processesToSuspend = globalProcessesToSuspend_;

    gameProfiles_[gameName] = profile;
    return true;
}

bool GameConfigManager::ParseProcessSuspension(const std::unordered_map<std::string, std::string>& values) {
    for (const auto& pair : values) {
        if (pair.second == "suspend" || pair.second == "1") {
            globalProcessesToSuspend_.push_back(pair.first);
        }
    }
    return true;
}

std::vector<int> GameConfigManager::ParseCoreList(const std::string& coreList) {
    std::vector<int> cores;
    std::stringstream ss(coreList);
    std::string item;

    while (std::getline(ss, item, ',')) {
        // Trim whitespace
        item.erase(0, item.find_first_not_of(" \t"));
        item.erase(item.find_last_not_of(" \t") + 1);
        
        try {
            cores.push_back(std::stoi(item));
        } catch (...) {
            std::cerr << "[GameConfigManager] Failed to parse core number: " << item << std::endl;
        }
    }

    return cores;
}

GameThreadConfig GameConfigManager::ParseThreadDesc(const std::string& threadDesc) {
    GameThreadConfig config;
    config.autoDetect = false;

    std::stringstream ss(threadDesc);
    std::string item;

    while (std::getline(ss, item, ',')) {
        size_t pos = item.find('=');
        if (pos != std::string::npos) {
            std::string key = item.substr(0, pos);
            std::string value = item.substr(pos + 1);

            // Trim whitespace
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);

            if (key == "priority") {
                config.priority = value;
            } else if (key == "affinity") {
                config.affinity = value;
            }
        }
    }

    return config;
}

std::unordered_map<std::string, std::unordered_map<std::string, std::string>> 
GameConfigManager::ParseINIFile(const std::string& content) {
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> sections;
    
    std::stringstream ss(content);
    std::string line;
    std::string currentSection;

    while (std::getline(ss, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        // Skip empty lines and comments
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }

        // Check for section header
        if (line[0] == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.length() - 2);
            sections[currentSection] = {};
        } else if (!currentSection.empty()) {
            // Parse key=value pair
            size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string key = line.substr(0, pos);
                std::string value = line.substr(pos + 1);

                // Trim whitespace
                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t") + 1);

                sections[currentSection][key] = value;
            }
        }
    }

    return sections;
}

