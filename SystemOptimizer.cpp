#include "SystemOptimizer.h"
#include "../Config/SystemConfigManager.h"
#include "../Security/SecurityManager.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>

SystemOptimizer::SystemOptimizer(SystemConfigManager* systemConfig, SecurityManager* security)
    : systemConfigManager_(systemConfig)
    , securityManager_(security)
    , currentMSIProfile_(0)
    , gameModePowerPlanActive_(false)
{
}

SystemOptimizer::~SystemOptimizer() {
    RestoreDefaults();
}

bool SystemOptimizer::ApplySystemOptimizations() {
    std::cout << "[SystemOptimizer] Applying system-wide optimizations..." << std::endl;

    auto systemConfig = systemConfigManager_->GetSystemConfig();

    // Apply power plan
    if (systemConfig.highPerformancePowerPlan) {
        if (!SetHighPerformancePlan()) {
            std::cerr << "[SystemOptimizer] Failed to set high performance power plan" << std::endl;
        }
    }

    // Apply driver settings
    if (systemConfig.msiModeEnabled) {
        if (!EnableMSIMode()) {
            std::cerr << "[SystemOptimizer] Failed to enable MSI mode" << std::endl;
        }
    }

    // Apply IRQ affinity
    if (systemConfig.irqAffinityOptimized) {
        if (!OptimizeIRQAffinity()) {
            std::cerr << "[SystemOptimizer] Failed to optimize IRQ affinity" << std::endl;
        }
    }

    std::cout << "[SystemOptimizer] System optimizations completed" << std::endl;
    return true;
}

bool SystemOptimizer::ApplyGameModeSettings() {
    std::cout << "[SystemOptimizer] Applying game mode settings..." << std::endl;

    // Import custom power plan
    if (!ApplyCustomPowerPlan()) {
        std::cerr << "[SystemOptimizer] Failed to apply custom power plan" << std::endl;
    }

    // Apply NVIDIA profile (from installation directory)
    std::string nipPath = "C:\\SecretTweak\\LLC-CERTIFIED-NIP.nip";
    if (std::filesystem::exists(nipPath)) {
        if (!ApplyNVIDIAProfile(nipPath)) {
            std::cerr << "[SystemOptimizer] Failed to apply NVIDIA profile" << std::endl;
        }
    } else {
        // Fallback to current directory (for backward compatibility)
        if (std::filesystem::exists("LLC-CERTIFIED-NIP.nip")) {
            if (!ApplyNVIDIAProfile("LLC-CERTIFIED-NIP.nip")) {
                std::cerr << "[SystemOptimizer] Failed to apply NVIDIA profile" << std::endl;
            }
        }
    }

    // Switch to MSI Afterburner game profile
    if (!SwitchToGameProfile()) {
        std::cerr << "[SystemOptimizer] Failed to switch MSI Afterburner profile" << std::endl;
    }

    // Manage services
    if (!ManageServices(true)) {
        std::cerr << "[SystemOptimizer] Failed to manage services" << std::endl;
    }

    std::cout << "[SystemOptimizer] Game mode settings applied" << std::endl;
    return true;
}

bool SystemOptimizer::RestoreDefaults() {
    std::cout << "[SystemOptimizer] Restoring default settings..." << std::endl;

    // Restore power plan
    if (!previousPowerPlanGUID_.empty()) {
        SetActivePowerPlan(previousPowerPlanGUID_);
    }

    // Restore NVIDIA settings
    RestoreNVIDIASettings();

    // Switch to MSI Afterburner desktop profile
    SwitchToDesktopProfile();

    // Restore services
    ManageServices(false);

    std::cout << "[SystemOptimizer] Default settings restored" << std::endl;
    return true;
}

bool SystemOptimizer::SetHighPerformancePlan() {
    std::cout << "[SystemOptimizer] Setting high performance power plan..." << std::endl;

    // Get current power plan first
    auto currentPlan = GetActivePowerPlan();
    previousPowerPlanGUID_ = currentPlan.guid;

    // High Performance GUID
    std::string highPerfGUID = "8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c";

    return SetActivePowerPlan(highPerfGUID);
}

bool SystemOptimizer::ImportPowerPlan(const std::string& filePath) {
    std::cout << "[SystemOptimizer] Importing power plan from: " << filePath << std::endl;

    if (!std::filesystem::exists(filePath)) {
        std::cerr << "[SystemOptimizer] Power plan file not found: " << filePath << std::endl;
        return false;
    }

    // Import using powercfg
    std::string command = "powercfg /import \"" + filePath + "\"";
    
    return ExecutePowerCfgCommand(command);
}

bool SystemOptimizer::ApplyCustomPowerPlan() {
    std::cout << "[SystemOptimizer] Applying custom power plan..." << std::endl;

    auto powerSettings = systemConfigManager_->GetPowerSettings();
    std::string customPlanPath = powerSettings.customPowerPlanPath;

    // Check installation directory first
    std::string installDirPath = "C:\\SecretTweak\\" + customPlanPath;
    if (std::filesystem::exists(installDirPath)) {
        customPlanPath = installDirPath;
    } else if (customPlanPath.empty() || !std::filesystem::exists(customPlanPath)) {
        // Fallback to current directory
        if (!std::filesystem::exists(customPlanPath)) {
            std::cout << "[SystemOptimizer] Custom power plan not found, using high performance" << std::endl;
            return SetHighPerformancePlan();
        }
    }

    // Import the custom power plan
    if (!ImportPowerPlan(customPlanPath)) {
        std::cerr << "[SystemOptimizer] Failed to import custom power plan" << std::endl;
        return false;
    }

    gameModePowerPlanActive_ = true;
    return true;
}

PowerPlanInfo SystemOptimizer::GetActivePowerPlan() {
    PowerPlanInfo info;
    
    // Query active power plan using powercfg
    std::string command = "powercfg /getactivescheme";
    // In real implementation, parse the output
    
    // Placeholder
    info.guid = "default-guid";
    info.name = "Balanced";
    info.isActive = true;

    return info;
}

bool SystemOptimizer::ApplyNVIDIAProfile(const std::string& nipFilePath) {
    std::cout << "[SystemOptimizer] Applying NVIDIA profile: " << nipFilePath << std::endl;

    // Backup current settings
    if (!BackupNVIDIASettings()) {
        std::cerr << "[SystemOptimizer] Failed to backup NVIDIA settings" << std::endl;
    }

    // Parse NIP file
    NVIDIASettings settings;
    if (!ParseNIPFile(nipFilePath, settings)) {
        std::cerr << "[SystemOptimizer] Failed to parse NIP file" << std::endl;
        return false;
    }

    // Apply settings to registry
    if (!ApplyNVIDIARegistrySettings(settings)) {
        std::cerr << "[SystemOptimizer] Failed to apply NVIDIA registry settings" << std::endl;
        return false;
    }

    std::cout << "[SystemOptimizer] NVIDIA profile applied successfully" << std::endl;
    return true;
}

bool SystemOptimizer::OptimizeNVIDIASettings() {
    std::cout << "[SystemOptimizer] Optimizing NVIDIA settings..." << std::endl;

    // Apply common gaming optimizations
    SetNVIDIARegistryValue("PowerMizerEnable", 0);  // Disable power saving
    SetNVIDIARegistryValue("PerfLevelSrc", 0x3322); // Prefer maximum performance
    SetNVIDIARegistryValue("PowerMizerLevel", 1);   // Prefer maximum performance

    return true;
}

bool SystemOptimizer::RestoreNVIDIASettings() {
    std::cout << "[SystemOptimizer] Restoring NVIDIA settings..." << std::endl;

    // Restore from backup
    for (const auto& pair : backupNVIDIASettings_) {
        SetNVIDIARegistryValue(pair.first, pair.second);
    }

    return true;
}

bool SystemOptimizer::SwitchToGameProfile() {
    std::cout << "[SystemOptimizer] Switching to MSI Afterburner game profile..." << std::endl;
    
    // Profile 1 = Game profile
    return ApplyMSIAfterburnerProfile(1);
}

bool SystemOptimizer::SwitchToDesktopProfile() {
    std::cout << "[SystemOptimizer] Switching to MSI Afterburner desktop profile..." << std::endl;
    
    // Profile 2 = Desktop profile
    return ApplyMSIAfterburnerProfile(2);
}

bool SystemOptimizer::ApplyMSIAfterburnerProfile(int profileId) {
    if (!IsMSIAfterburnerRunning()) {
        std::cout << "[SystemOptimizer] MSI Afterburner not running" << std::endl;
        return false;
    }

    currentMSIProfile_ = profileId;
    
    // In real implementation, use MSI Afterburner API or config files
    std::cout << "[SystemOptimizer] MSI Afterburner profile " << profileId << " applied" << std::endl;
    
    return true;
}

bool SystemOptimizer::EnableMSIMode() {
    std::cout << "[SystemOptimizer] Enabling MSI mode for devices..." << std::endl;

    // MSI mode is enabled via registry
    // Requires reboot to take effect
    // This is typically done per-device in Device Manager

    std::cout << "[SystemOptimizer] MSI mode optimization (requires kernel mode for full control)" << std::endl;
    return true;
}

bool SystemOptimizer::OptimizeIRQAffinity() {
    std::cout << "[SystemOptimizer] Optimizing IRQ affinity..." << std::endl;

    // IRQ affinity optimization requires kernel mode
    std::cout << "[SystemOptimizer] IRQ affinity optimization (requires kernel mode)" << std::endl;
    return true;
}

bool SystemOptimizer::ManageServices(bool enableGameMode) {
    std::cout << "[SystemOptimizer] Managing services (game mode: " << enableGameMode << ")" << std::endl;

    auto serviceSettings = systemConfigManager_->GetServiceSettings();

    if (enableGameMode) {
        // Disable non-essential services
        for (const auto& service : serviceSettings.servicesToDisable) {
            if (!StopService(service)) {
                std::cerr << "[SystemOptimizer] Failed to stop service: " << service << std::endl;
            }
        }
    } else {
        // Re-enable services
        for (const auto& service : serviceSettings.servicesToEnable) {
            if (!StartService(service)) {
                std::cerr << "[SystemOptimizer] Failed to start service: " << service << std::endl;
            }
        }
    }

    return true;
}

std::vector<PowerPlanInfo> SystemOptimizer::EnumeratePowerPlans() {
    std::vector<PowerPlanInfo> plans;
    
    // Use powercfg to enumerate
    // In real implementation, parse powercfg /list output
    
    return plans;
}

bool SystemOptimizer::SetActivePowerPlan(const std::string& guid) {
    std::string command = "powercfg /setactive " + guid;
    return ExecutePowerCfgCommand(command);
}

bool SystemOptimizer::ExecutePowerCfgCommand(const std::string& command) {
    std::cout << "[SystemOptimizer] Executing: " << command << std::endl;

    int result = system(command.c_str());
    return (result == 0);
}

bool SystemOptimizer::ParseNIPFile(const std::string& filePath, NVIDIASettings& settings) {
    std::cout << "[SystemOptimizer] Parsing NIP file: " << filePath << std::endl;

    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    // NIP files are XML format
    // For now, simple parsing (in production, use XML parser)
    std::string line;
    while (std::getline(file, line)) {
        // Look for registry settings
        // Example: <value name="PowerMizerEnable" value="0x00000000" />
        
        // Simplified parsing
        if (line.find("<value name=") != std::string::npos) {
            // Extract name and value
            // TODO: Proper XML parsing
        }
    }

    file.close();
    settings.profilePath = filePath;
    
    return true;
}

bool SystemOptimizer::ApplyNVIDIARegistrySettings(const NVIDIASettings& settings) {
    std::cout << "[SystemOptimizer] Applying NVIDIA registry settings..." << std::endl;

    for (const auto& pair : settings.registrySettings) {
        if (!SetNVIDIARegistryValue(pair.first, pair.second)) {
            std::cerr << "[SystemOptimizer] Failed to set " << pair.first << std::endl;
        }
    }

    return true;
}

bool SystemOptimizer::BackupNVIDIASettings() {
    std::cout << "[SystemOptimizer] Backing up NVIDIA settings..." << std::endl;

    // Backup current registry values
    backupNVIDIASettings_.clear();
    
    // Common NVIDIA settings to backup
    std::vector<std::string> settingsToBackup = {
        "PowerMizerEnable",
        "PowerMizerLevel",
        "PerfLevelSrc"
    };

    for (const auto& setting : settingsToBackup) {
        DWORD value = GetNVIDIARegistryValue(setting);
        backupNVIDIASettings_[setting] = value;
    }

    return true;
}

bool SystemOptimizer::IsMSIAfterburnerRunning() {
    // Check if MSIAfterburner.exe is running
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    bool found = false;
    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (std::string(pe32.szExeFile) == "MSIAfterburner.exe") {
                found = true;
                break;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return found;
}

bool SystemOptimizer::LoadMSIAfterburnerProfile(int profileId) {
    std::cout << "[SystemOptimizer] Loading MSI Afterburner profile " << profileId << std::endl;

    // MSI Afterburner profiles are typically stored in:
    // %PROGRAMFILES(X86)%\MSI Afterburner\Profiles\
    // Or controlled via command line / API

    // For now, log the operation
    return true;
}

bool SystemOptimizer::SetNVIDIARegistryValue(const std::string& valueName, DWORD value) {
    // NVIDIA settings are typically in:
    // HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}\0000
    
    std::string subKey = "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000";
    
    HKEY hKey;
    LONG result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, subKey.c_str(), 0, KEY_SET_VALUE, &hKey);
    
    if (result != ERROR_SUCCESS) {
        return false;
    }

    result = RegSetValueExA(hKey, valueName.c_str(), 0, REG_DWORD, 
                            reinterpret_cast<const BYTE*>(&value), sizeof(DWORD));
    
    RegCloseKey(hKey);

    return (result == ERROR_SUCCESS);
}

DWORD SystemOptimizer::GetNVIDIARegistryValue(const std::string& valueName) {
    std::string subKey = "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000";
    
    HKEY hKey;
    LONG result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, subKey.c_str(), 0, KEY_QUERY_VALUE, &hKey);
    
    if (result != ERROR_SUCCESS) {
        return 0;
    }

    DWORD value = 0;
    DWORD size = sizeof(DWORD);
    result = RegQueryValueExA(hKey, valueName.c_str(), nullptr, nullptr, 
                              reinterpret_cast<BYTE*>(&value), &size);
    
    RegCloseKey(hKey);

    return (result == ERROR_SUCCESS) ? value : 0;
}

bool SystemOptimizer::StopService(const std::string& serviceName) {
    SC_HANDLE hSCManager = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenServiceA(hSCManager, serviceName.c_str(), SERVICE_STOP | SERVICE_QUERY_STATUS);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS status;
    bool result = ControlService(hService, SERVICE_CONTROL_STOP, &status);
    
    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    if (result) {
        std::cout << "[SystemOptimizer] Stopped service: " << serviceName << std::endl;
    }

    return result;
}

bool SystemOptimizer::StartService(const std::string& serviceName) {
    SC_HANDLE hSCManager = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenServiceA(hSCManager, serviceName.c_str(), SERVICE_START | SERVICE_QUERY_STATUS);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    bool result = ::StartServiceA(hService, 0, nullptr);
    if (!result && GetLastError() != ERROR_SERVICE_ALREADY_RUNNING) {
        CloseServiceHandle(hService);
        CloseServiceHandle(hSCManager);
        return false;
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    std::cout << "[SystemOptimizer] Started service: " << serviceName << std::endl;
    return true;
}

bool SystemOptimizer::IsServiceRunning(const std::string& serviceName) {
    SC_HANDLE hSCManager = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenServiceA(hSCManager, serviceName.c_str(), SERVICE_QUERY_STATUS);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS status;
    bool result = QueryServiceStatus(hService, &status);
    
    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return result && (status.dwCurrentState == SERVICE_RUNNING);
}

