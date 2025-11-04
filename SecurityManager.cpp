#include "SecurityManager.h"
#include <iostream>
#include <algorithm>

// Critical system processes - NEVER touch these
const std::vector<std::string> SecurityManager::CRITICAL_SYSTEM_PROCESSES = {
    "csrss.exe",
    "winlogon.exe",
    "services.exe",
    "lsass.exe",
    "smss.exe",
    "System",
    "svchost.exe",
    "explorer.exe",
    "dwm.exe",
    "taskhostw.exe",
    "ctfmon.exe"
};

// Anti-cheat processes - NEVER touch these
const std::vector<std::string> SecurityManager::ANTICHEAT_PROCESSES = {
    "EasyAntiCheat.exe",
    "BattlEye.exe",
    "FaceItService.exe",
    "vgc.exe",
    "vanguard.exe",
    "RiotClientServices.exe",
    "Battle.net.exe",
    "Steam.exe",
    "EpicGamesLauncher.exe"
};

// Safe to suspend processes
const std::vector<std::string> SecurityManager::SAFE_TO_SUSPEND_PROCESSES = {
    "Everything64.exe",
    "PowerToys.exe",
    "Dropbox.exe",
    "OneDrive.exe",
    "GoogleDriveFS.exe",
    "Discord.exe",
    "Spotify.exe",
    "Teams.exe",
    "zoom.exe",
    "msedge.exe",
    "chrome.exe",
    "firefox.exe",
    "SearchUI.exe",
    "Widgets.exe"
};

// Allowed registry paths
const std::vector<std::string> SecurityManager::ALLOWED_REGISTRY_PATHS = {
    "SYSTEM\\CurrentControlSet\\Control\\Power\\PowerSettings",
    "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\GameDVR",
    "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers",
    "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", // GPU
    "SYSTEM\\CurrentControlSet\\Services"
};

// User mode allowed operations
const std::set<OperationType> SecurityManager::USER_MODE_ALLOWED_OPERATIONS = {
    OperationType::THREAD_PRIORITY,
    OperationType::PROCESS_AFFINITY,
    OperationType::POWER_PLAN,
    OperationType::PROCESS_SUSPEND,
    OperationType::REGISTRY_WRITE,
    OperationType::SERVICE_MANAGE
};

// Kernel mode allowed operations (via driver)
const std::set<OperationType> SecurityManager::KERNEL_MODE_ALLOWED_OPERATIONS = {
    OperationType::KERNEL_MEMORY_ACCESS,
    OperationType::PROTECTED_THREAD_ACCESS,
    OperationType::KERNEL_VARIABLE_MANIPULATION
};

SecurityManager::SecurityManager() = default;
SecurityManager::~SecurityManager() = default;

bool SecurityManager::Initialize() {
    std::cout << "[SecurityManager] Initializing security manager..." << std::endl;
    std::cout << "[SecurityManager] Loaded " << CRITICAL_SYSTEM_PROCESSES.size() << " critical processes" << std::endl;
    std::cout << "[SecurityManager] Loaded " << ANTICHEAT_PROCESSES.size() << " anti-cheat processes" << std::endl;
    std::cout << "[SecurityManager] Loaded " << SAFE_TO_SUSPEND_PROCESSES.size() << " safe-to-suspend processes" << std::endl;
    return true;
}

bool SecurityManager::IsOperationAllowed(OperationType operation, Mode mode) {
    if (mode == Mode::USER_MODE) {
        bool allowed = USER_MODE_ALLOWED_OPERATIONS.count(operation) > 0;
        
        if (!allowed) {
            LogSecurityViolation("Operation not allowed in user mode");
        }
        
        return allowed;
    } else {
        // Kernel mode - check kernel allowed operations
        bool allowed = KERNEL_MODE_ALLOWED_OPERATIONS.count(operation) > 0;
        
        if (!allowed) {
            LogSecurityViolation("Operation not allowed in kernel mode");
        }
        
        return allowed;
    }
}

bool SecurityManager::ValidateOperation(const std::string& operationName, Mode mode) {
    // Convert string to OperationType and validate
    // For now, simplified implementation
    return true;
}

bool SecurityManager::IsProcessSafeToSuspend(const std::string& processName) {
    // Check if process is critical
    if (IsCriticalProcess(processName)) {
        LogSecurityWarning("Attempt to suspend critical process: " + processName);
        return false;
    }

    // Check if process is anti-cheat
    if (IsAntiCheatProcess(processName)) {
        LogSecurityWarning("Attempt to suspend anti-cheat process: " + processName);
        return false;
    }

    // Check if process is in safe list
    if (ContainsString(SAFE_TO_SUSPEND_PROCESSES, processName)) {
        return true;
    }

    // Unknown process - be conservative
    LogSecurityWarning("Unknown process, not in safe list: " + processName);
    return false;
}

bool SecurityManager::IsSystemProcess(const std::string& processName) {
    return ContainsString(CRITICAL_SYSTEM_PROCESSES, processName);
}

bool SecurityManager::IsCriticalProcess(const std::string& processName) {
    return IsSystemProcess(processName) || IsAntiCheatProcess(processName);
}

bool SecurityManager::IsAntiCheatProcess(const std::string& processName) {
    return ContainsString(ANTICHEAT_PROCESSES, processName);
}

bool SecurityManager::IsRegistryPathAllowed(const std::string& registryPath) {
    for (const auto& allowedPath : ALLOWED_REGISTRY_PATHS) {
        if (PathStartsWith(registryPath, allowedPath)) {
            return true;
        }
    }

    LogSecurityWarning("Registry path not allowed: " + registryPath);
    return false;
}

void SecurityManager::LogSecurityViolation(const std::string& violation) {
    std::cerr << "[SECURITY VIOLATION] " << violation << std::endl;
}

void SecurityManager::LogSecurityWarning(const std::string& warning) {
    std::cout << "[SECURITY WARNING] " << warning << std::endl;
}

bool SecurityManager::ContainsString(const std::vector<std::string>& vec, const std::string& str) {
    return std::find(vec.begin(), vec.end(), str) != vec.end();
}

bool SecurityManager::PathStartsWith(const std::string& path, const std::string& prefix) {
    if (path.length() < prefix.length()) {
        return false;
    }

    std::string pathUpper = path;
    std::string prefixUpper = prefix;
    
    std::transform(pathUpper.begin(), pathUpper.end(), pathUpper.begin(), ::toupper);
    std::transform(prefixUpper.begin(), prefixUpper.end(), prefixUpper.begin(), ::toupper);

    return pathUpper.find(prefixUpper) == 0;
}

