#include "SystemConfigManager.h"
#include "ConfigManager.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

SystemConfigManager::SystemConfigManager()
    : version_("1.0")
{
    // Initialize default settings
    driverSettings_.msiModeEnabled = true;
    driverSettings_.irqAffinityOptimized = true;
    
    powerSettings_.highPerformanceEnabled = true;
    powerSettings_.customPowerPlanPath = "arsenza.pow";
}

SystemConfigManager::~SystemConfigManager() = default;

bool SystemConfigManager::Initialize() {
    std::cout << "[SystemConfigManager] Initializing..." << std::endl;
    return true;
}

bool SystemConfigManager::LoadConfig(const std::string& configPath) {
    std::cout << "[SystemConfigManager] Loading config from: " << configPath << std::endl;
    
    configPath_ = configPath;
    
    std::ifstream file(configPath);
    if (!file.is_open()) {
        std::cerr << "[SystemConfigManager] Failed to open config file" << std::endl;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return ParseINI(buffer.str());
}

bool SystemConfigManager::CreateDefaultConfig() {
    std::cout << "[SystemConfigManager] Creating default system_priorities.cfg..." << std::endl;

    std::ofstream file("system_priorities.cfg");
    if (!file.is_open()) {
        std::cerr << "[SystemConfigManager] Failed to create default config" << std::endl;
        return false;
    }

    // Write default configuration
    file << "[System]\n";
    file << "version=1.0\n\n";

    file << "[ProcessesToSuspend]\n";
    file << "Everything64.exe=1\n";
    file << "PowerToys.exe=1\n";
    file << "Dropbox.exe=1\n";
    file << "OneDrive.exe=1\n";
    file << "GoogleDriveFS.exe=1\n";
    file << "Discord.exe=1\n";
    file << "Spotify.exe=1\n";
    file << "Teams.exe=1\n";
    file << "zoom.exe=1\n";
    file << "msedge.exe=1\n";
    file << "chrome.exe=1\n";
    file << "firefox.exe=1\n\n";

    file << "[Driver_Settings]\n";
    file << "MSI_Mode=enabled\n";
    file << "IRQ_Affinity=optimized\n\n";

    file << "[Power_Management]\n";
    file << "High_Performance=enabled\n";
    file << "Custom_Power_Plan=arsenza.pow\n\n";

    file << "[Services]\n";
    file << "# Services to disable during gaming\n";
    file << "disable=SysMain\n";
    file << "disable=DiagTrack\n";
    file << "disable=WSearch\n";
    file << "# Services to enable\n";
    file << "enable=Audiosrv\n";

    file.close();

    std::cout << "[SystemConfigManager] Default config created successfully" << std::endl;
    return true;
}

SystemConfig SystemConfigManager::GetSystemConfig() {
    SystemConfig config;
    config.msiModeEnabled = driverSettings_.msiModeEnabled;
    config.irqAffinityOptimized = driverSettings_.irqAffinityOptimized;
    config.highPerformancePowerPlan = powerSettings_.highPerformanceEnabled;
    config.processesToSuspend = globalProcessesToSuspend_;
    config.driverSettings = driverSettings_.customSettings;
    return config;
}

DriverSettings SystemConfigManager::GetDriverSettings() {
    return driverSettings_;
}

PowerManagementSettings SystemConfigManager::GetPowerSettings() {
    return powerSettings_;
}

ServiceSettings SystemConfigManager::GetServiceSettings() {
    return serviceSettings_;
}

std::vector<std::string> SystemConfigManager::GetGlobalProcessesToSuspend() const {
    return globalProcessesToSuspend_;
}

bool SystemConfigManager::ParseINI(const std::string& content) {
    auto sections = ParseINIFile(content);

    // Parse [ProcessesToSuspend] section
    if (sections.find("ProcessesToSuspend") != sections.end()) {
        ParseProcessesToSuspend(sections["ProcessesToSuspend"]);
    }

    // Parse [Driver_Settings] section
    if (sections.find("Driver_Settings") != sections.end()) {
        ParseDriverSettings(sections["Driver_Settings"]);
    }

    // Parse [Power_Management] section
    if (sections.find("Power_Management") != sections.end()) {
        ParsePowerManagement(sections["Power_Management"]);
    }

    // Parse [Services] section
    if (sections.find("Services") != sections.end()) {
        ParseServiceSettings(sections["Services"]);
    }

    return true;
}

bool SystemConfigManager::ParseProcessesToSuspend(const std::unordered_map<std::string, std::string>& values) {
    for (const auto& pair : values) {
        if (pair.second == "1" || pair.second == "true" || pair.second == "enabled") {
            globalProcessesToSuspend_.push_back(pair.first);
        }
    }
    return true;
}

bool SystemConfigManager::ParseDriverSettings(const std::unordered_map<std::string, std::string>& values) {
    if (values.find("MSI_Mode") != values.end()) {
        driverSettings_.msiModeEnabled = StringToBool(values.at("MSI_Mode"));
    }

    if (values.find("IRQ_Affinity") != values.end()) {
        driverSettings_.irqAffinityOptimized = (values.at("IRQ_Affinity") == "optimized");
    }

    // Store all custom settings
    for (const auto& pair : values) {
        driverSettings_.customSettings[pair.first] = pair.second;
    }

    return true;
}

bool SystemConfigManager::ParsePowerManagement(const std::unordered_map<std::string, std::string>& values) {
    if (values.find("High_Performance") != values.end()) {
        powerSettings_.highPerformanceEnabled = StringToBool(values.at("High_Performance"));
    }

    if (values.find("Custom_Power_Plan") != values.end()) {
        powerSettings_.customPowerPlanPath = values.at("Custom_Power_Plan");
    }

    return true;
}

bool SystemConfigManager::ParseServiceSettings(const std::unordered_map<std::string, std::string>& values) {
    for (const auto& pair : values) {
        if (pair.first == "disable") {
            serviceSettings_.servicesToDisable.push_back(pair.second);
        } else if (pair.first == "enable") {
            serviceSettings_.servicesToEnable.push_back(pair.second);
        }
    }
    return true;
}

std::unordered_map<std::string, std::unordered_map<std::string, std::string>> 
SystemConfigManager::ParseINIFile(const std::string& content) {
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

bool SystemConfigManager::StringToBool(const std::string& str) {
    std::string lower = str;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    return (lower == "true" || lower == "1" || lower == "enabled" || lower == "yes");
}

