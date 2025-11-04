#include "ConfigManager.h"
#include "GameConfigManager.h"
#include "SystemConfigManager.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>

ConfigManager::ConfigManager()
    : hasAutoOptimizeConfig_(false)
{
    gameConfigManager_ = std::make_unique<GameConfigManager>();
    systemConfigManager_ = std::make_unique<SystemConfigManager>();
}

ConfigManager::~ConfigManager() = default;

bool ConfigManager::LoadAllConfigs() {
    std::cout << "[ConfigManager] Loading all configurations..." << std::endl;

    bool success = true;

    // Load game priorities
    if (!gameConfigManager_->LoadConfig(GetGamePrioritiesPath())) {
        std::cerr << "[ConfigManager] Failed to load game_priorities.cfg" << std::endl;
        success = false;
    }

    // Load system priorities
    if (!systemConfigManager_->LoadConfig(GetSystemPrioritiesPath())) {
        std::cerr << "[ConfigManager] Failed to load system_priorities.cfg" << std::endl;
        success = false;
    }

    // Try to load auto-optimize config (optional)
    if (FileExists(GetAutoOptimizePath())) {
        if (LoadAutoOptimizeConfig()) {
            std::cout << "[ConfigManager] Loaded SecretTweakGameMode.cfg" << std::endl;
            hasAutoOptimizeConfig_ = true;
        }
    } else {
        std::cout << "[ConfigManager] SecretTweakGameMode.cfg not found (will be created on auto-optimize)" << std::endl;
    }

    return success;
}

bool ConfigManager::SaveConfig(const std::string& configType, const std::string& content) {
    std::string path;
    
    if (configType == "game") {
        path = GetGamePrioritiesPath();
    } else if (configType == "system") {
        path = GetSystemPrioritiesPath();
    } else if (configType == "auto") {
        path = GetAutoOptimizePath();
    } else if (configType == "user") {
        path = GetUserSettingsPath();
    } else {
        std::cerr << "[ConfigManager] Unknown config type: " << configType << std::endl;
        return false;
    }

    return WriteFile(path, content);
}

bool ConfigManager::ReloadConfigs() {
    std::cout << "[ConfigManager] Reloading configurations..." << std::endl;
    return LoadAllConfigs();
}

GameConfig ConfigManager::GetGameConfig(const std::string& gameName) {
    return gameConfigManager_->GetGameConfig(gameName);
}

SystemConfig ConfigManager::GetSystemConfig() {
    return systemConfigManager_->GetSystemConfig();
}

bool ConfigManager::LoadAutoOptimizeConfig() {
    if (!FileExists(GetAutoOptimizePath())) {
        return false;
    }

    autoOptimizeContent_ = ReadFile(GetAutoOptimizePath());
    if (autoOptimizeContent_.empty()) {
        return false;
    }

    hasAutoOptimizeConfig_ = true;
    
    // Parse and merge with game and system configs
    // Auto-optimize config takes priority
    // TODO: Implement merging logic
    
    return true;
}

bool ConfigManager::SaveAutoOptimizeConfig(const std::string& content) {
    if (WriteFile(GetAutoOptimizePath(), content)) {
        autoOptimizeContent_ = content;
        hasAutoOptimizeConfig_ = true;
        return true;
    }
    return false;
}

bool ConfigManager::HasAutoOptimizeConfig() const {
    return hasAutoOptimizeConfig_;
}

bool ConfigManager::ValidateConfig(const std::string& configPath) {
    if (!FileExists(configPath)) {
        return false;
    }

    // Basic validation - check if file is readable
    std::ifstream file(configPath);
    if (!file.is_open()) {
        return false;
    }

    // Check if file has content
    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.close();

    return size > 0;
}

bool ConfigManager::FileExists(const std::string& path) {
    return std::filesystem::exists(path);
}

std::string ConfigManager::ReadFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[ConfigManager] Failed to open file: " << path << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return buffer.str();
}

bool ConfigManager::WriteFile(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "[ConfigManager] Failed to create/open file: " << path << std::endl;
        return false;
    }

    file << content;
    file.close();

    std::cout << "[ConfigManager] Successfully wrote file: " << path << std::endl;
    return true;
}

