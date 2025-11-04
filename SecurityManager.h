#pragma once

#include <string>
#include <vector>
#include <set>
#include <windows.h>

enum class OperationType {
    THREAD_PRIORITY,
    PROCESS_AFFINITY,
    POWER_PLAN,
    PROCESS_SUSPEND,
    REGISTRY_WRITE,
    SERVICE_MANAGE,
    KERNEL_MEMORY_ACCESS,
    PROTECTED_THREAD_ACCESS,
    KERNEL_VARIABLE_MANIPULATION,
    SYSTEM_FILE_MODIFICATION,
    BIOS_SETTINGS_CHANGE,
    WINDOWS_DEFENDER_DISABLE
};

enum class Mode {
    USER_MODE,
    KERNEL_MODE
};

class SecurityManager {
public:
    SecurityManager();
    ~SecurityManager();

    // Initialization
    bool Initialize();

    // Operation validation
    bool IsOperationAllowed(OperationType operation, Mode mode);
    bool ValidateOperation(const std::string& operationName, Mode mode);

    // Process validation
    bool IsProcessSafeToSuspend(const std::string& processName);
    bool IsSystemProcess(const std::string& processName);
    bool IsCriticalProcess(const std::string& processName);
    bool IsAntiCheatProcess(const std::string& processName);

    // Registry validation
    bool IsRegistryPathAllowed(const std::string& registryPath);

    // Logging
    void LogSecurityViolation(const std::string& violation);
    void LogSecurityWarning(const std::string& warning);

private:
    // Critical system processes - NEVER touch
    static const std::vector<std::string> CRITICAL_SYSTEM_PROCESSES;
    
    // Anti-cheat processes - NEVER touch
    static const std::vector<std::string> ANTICHEAT_PROCESSES;
    
    // Safe to suspend processes
    static const std::vector<std::string> SAFE_TO_SUSPEND_PROCESSES;

    // Allowed registry paths
    static const std::vector<std::string> ALLOWED_REGISTRY_PATHS;

    // Allowed operations per mode
    static const std::set<OperationType> USER_MODE_ALLOWED_OPERATIONS;
    static const std::set<OperationType> KERNEL_MODE_ALLOWED_OPERATIONS;

    // Helper methods
    bool ContainsString(const std::vector<std::string>& vec, const std::string& str);
    bool PathStartsWith(const std::string& path, const std::string& prefix);
};

