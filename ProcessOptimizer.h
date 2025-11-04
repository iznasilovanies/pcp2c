#pragma once

#include <string>
#include <vector>
#include <memory>
#include <windows.h>

// Forward declarations
class GameConfigManager;
class SecurityManager;
class ThreadOptimizer;
class KernelCommManager;

struct ProcessInfo {
    DWORD processId;
    std::string processName;
    HANDLE processHandle;
    std::vector<DWORD> threadIds;
};

class ProcessOptimizer {
public:
    ProcessOptimizer(GameConfigManager* gameConfig, SecurityManager* security);
    ~ProcessOptimizer();

    // Main optimization
    bool OptimizeForGame(const std::string& gameName, bool useKernelMode);
    bool RestoreSystem();

    // User-mode optimizations
    bool UserModeOptimizations(const std::string& gameName);
    
    // Kernel-mode optimizations (requires kernel driver)
    bool KernelModeOptimizations(const std::string& gameName);
    bool ProtectCriticalThreads();
    bool OptimizeIRQAffinity();
    bool IsolateSystemCores();

    // Process management
    bool SuspendBackgroundProcesses(const std::vector<std::string>& processNames);
    bool ResumeBackgroundProcesses();
    
    // Process detection
    ProcessInfo FindGameProcess(const std::string& gameName);
    std::vector<ProcessInfo> GetAllProcesses();

private:
    GameConfigManager* gameConfigManager_;
    SecurityManager* securityManager_;
    std::unique_ptr<ThreadOptimizer> threadOptimizer_;
    KernelCommManager* kernelComm_;

    std::vector<HANDLE> suspendedProcesses_;
    std::string currentGame_;

    // Helper methods
    bool SuspendProcess(DWORD processId);
    bool ResumeProcess(DWORD processId);
    bool SetProcessPriority(DWORD processId, DWORD priorityClass);
    bool SetProcessAffinity(DWORD processId, DWORD_PTR affinityMask);
    
    DWORD GetProcessIdByName(const std::string& processName);
    std::string GetProcessNameById(DWORD processId);
    bool IsProcessRunning(const std::string& processName);
};

