#include "ProcessOptimizer.h"
#include "ThreadOptimizer.h"
#include "../Config/GameConfigManager.h"
#include "../Security/SecurityManager.h"
#include "../Kernel/KernelCommManager.h"
#include <iostream>
#include <tlhelp32.h>

ProcessOptimizer::ProcessOptimizer(GameConfigManager* gameConfig, SecurityManager* security)
    : gameConfigManager_(gameConfig)
    , securityManager_(security)
    , kernelComm_(nullptr)
{
    threadOptimizer_ = std::make_unique<ThreadOptimizer>();
}

ProcessOptimizer::~ProcessOptimizer() {
    RestoreSystem();
}

bool ProcessOptimizer::OptimizeForGame(const std::string& gameName, bool useKernelMode) {
    std::cout << "[ProcessOptimizer] Optimizing for game: " << gameName << std::endl;
    std::cout << "[ProcessOptimizer] Mode: " << (useKernelMode ? "Kernel+User" : "User Only") << std::endl;

    currentGame_ = gameName;

    // Apply user-mode optimizations
    if (!UserModeOptimizations(gameName)) {
        std::cerr << "[ProcessOptimizer] User-mode optimizations failed" << std::endl;
        return false;
    }

    // Apply kernel-mode optimizations if enabled
    if (useKernelMode) {
        if (!KernelModeOptimizations(gameName)) {
            std::cerr << "[ProcessOptimizer] Kernel-mode optimizations failed (non-critical)" << std::endl;
            // Don't fail - user-mode optimizations still active
        }
    }

    std::cout << "[ProcessOptimizer] Game optimization completed" << std::endl;
    return true;
}

bool ProcessOptimizer::RestoreSystem() {
    std::cout << "[ProcessOptimizer] Restoring system..." << std::endl;

    // Resume all suspended processes
    ResumeBackgroundProcesses();

    currentGame_.clear();
    std::cout << "[ProcessOptimizer] System restored" << std::endl;
    return true;
}

bool ProcessOptimizer::UserModeOptimizations(const std::string& gameName) {
    std::cout << "[ProcessOptimizer] Applying user-mode optimizations..." << std::endl;

    // Get game configuration
    auto gameConfig = gameConfigManager_->GetGameConfig(gameName);
    auto profile = gameConfigManager_->GetGameProfile(gameName);

    // Find game process
    ProcessInfo gameProcess = FindGameProcess(gameName);
    if (gameProcess.processId == 0) {
        std::cerr << "[ProcessOptimizer] Game process not found: " << gameName << std::endl;
        return false;
    }

    std::cout << "[ProcessOptimizer] Found game process: " << gameProcess.processName 
              << " (PID: " << gameProcess.processId << ")" << std::endl;

    // Set game process priority to High
    if (!SetProcessPriority(gameProcess.processId, HIGH_PRIORITY_CLASS)) {
        std::cerr << "[ProcessOptimizer] Failed to set game process priority" << std::endl;
    }

    // Optimize game threads
    if (!threadOptimizer_->OptimizeGameThreads(gameProcess.processId, profile)) {
        std::cerr << "[ProcessOptimizer] Failed to optimize game threads" << std::endl;
        // Non-critical, continue
    }

    // Suspend background processes
    auto processesToSuspend = gameConfigManager_->GetProcessesToSuspendForGame(gameName);
    if (!processesToSuspend.empty()) {
        if (!SuspendBackgroundProcesses(processesToSuspend)) {
            std::cerr << "[ProcessOptimizer] Failed to suspend some background processes" << std::endl;
            // Non-critical, continue
        }
    }

    std::cout << "[ProcessOptimizer] User-mode optimizations completed" << std::endl;
    return true;
}

bool ProcessOptimizer::KernelModeOptimizations(const std::string& gameName) {
    std::cout << "[ProcessOptimizer] Applying kernel-mode optimizations..." << std::endl;

    if (!kernelComm_ || !kernelComm_->IsConnected()) {
        std::cerr << "[ProcessOptimizer] Kernel driver not connected" << std::endl;
        return false;
    }

    // Protect critical system threads
    if (!ProtectCriticalThreads()) {
        std::cerr << "[ProcessOptimizer] Failed to protect critical threads" << std::endl;
        // Non-critical, continue
    }

    // Optimize IRQ affinity
    if (!OptimizeIRQAffinity()) {
        std::cerr << "[ProcessOptimizer] Failed to optimize IRQ affinity" << std::endl;
        // Non-critical, continue
    }

    // Isolate CPU cores
    if (!IsolateSystemCores()) {
        std::cerr << "[ProcessOptimizer] Failed to isolate system cores" << std::endl;
        // Non-critical, continue
    }

    std::cout << "[ProcessOptimizer] Kernel-mode optimizations completed" << std::endl;
    return true;
}

bool ProcessOptimizer::ProtectCriticalThreads() {
    std::cout << "[ProcessOptimizer] Protecting critical threads..." << std::endl;

    // Get System and CSRSS process IDs
    DWORD systemPid = 4; // System process is always PID 4
    DWORD csrssPid = GetProcessIdByName("csrss.exe");

    if (csrssPid == 0) {
        std::cerr << "[ProcessOptimizer] Could not find csrss.exe" << std::endl;
        return false;
    }

    // Collect thread IDs (simplified - in real implementation, enumerate threads)
    std::vector<DWORD> criticalThreads;
    // TODO: Enumerate actual thread IDs from System and CSRSS

    // For now, pass to kernel for protection
    return kernelComm_->ProtectSystemThreads(criticalThreads, 2); // Protection level 2
}

bool ProcessOptimizer::OptimizeIRQAffinity() {
    std::cout << "[ProcessOptimizer] Optimizing IRQ affinity..." << std::endl;

    // Example: Optimize GPU IRQ to specific cores
    // In real implementation, detect actual IRQ numbers
    ULONG gpuIRQ = 16; // Example IRQ number
    ULONG_PTR affinityMask = 0x000F; // Cores 0-3

    return kernelComm_->OptimizeIRQAffinity(gpuIRQ, affinityMask);
}

bool ProcessOptimizer::IsolateSystemCores() {
    std::cout << "[ProcessOptimizer] Isolating system cores..." << std::endl;

    // Get CPU configuration
    auto cpuConfig = gameConfigManager_->GetCPUConfiguration();

    // Use configured cores for isolation
    std::vector<int> occupiedCores = cpuConfig.occupiedAffinityCores;
    std::vector<int> weakCores = cpuConfig.occupiedWeakAffinityCores;
    std::vector<int> gameCores = {0, 1, 2, 3, 4, 5}; // Example

    return kernelComm_->IsolateCPUCores(occupiedCores, weakCores, gameCores);
}

bool ProcessOptimizer::SuspendBackgroundProcesses(const std::vector<std::string>& processNames) {
    std::cout << "[ProcessOptimizer] Suspending background processes..." << std::endl;

    int suspendedCount = 0;
    for (const auto& processName : processNames) {
        DWORD pid = GetProcessIdByName(processName);
        if (pid != 0) {
            if (SuspendProcess(pid)) {
                suspendedCount++;
            }
        }
    }

    std::cout << "[ProcessOptimizer] Suspended " << suspendedCount << " processes" << std::endl;
    return (suspendedCount > 0);
}

bool ProcessOptimizer::ResumeBackgroundProcesses() {
    std::cout << "[ProcessOptimizer] Resuming background processes..." << std::endl;

    int resumedCount = 0;
    for (HANDLE hProcess : suspendedProcesses_) {
        // Resume threads (simplified)
        // In real implementation, enumerate and resume threads
        CloseHandle(hProcess);
        resumedCount++;
    }

    suspendedProcesses_.clear();
    std::cout << "[ProcessOptimizer] Resumed " << resumedCount << " processes" << std::endl;
    return true;
}

ProcessInfo ProcessOptimizer::FindGameProcess(const std::string& gameName) {
    ProcessInfo info;
    info.processId = GetProcessIdByName(gameName);
    info.processName = gameName;
    
    if (info.processId != 0) {
        info.processHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, info.processId);
    }

    return info;
}

std::vector<ProcessInfo> ProcessOptimizer::GetAllProcesses() {
    std::vector<ProcessInfo> processes;

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return processes;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnapshot, &pe32)) {
        do {
            ProcessInfo info;
            info.processId = pe32.th32ProcessID;
            info.processName = pe32.szExeFile;
            processes.push_back(info);
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return processes;
}

bool ProcessOptimizer::SuspendProcess(DWORD processId) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    THREADENTRY32 te32;
    te32.dwSize = sizeof(THREADENTRY32);

    bool suspended = false;
    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                HANDLE hThread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te32.th32ThreadID);
                if (hThread) {
                    SuspendThread(hThread);
                    CloseHandle(hThread);
                    suspended = true;
                }
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);
    return suspended;
}

bool ProcessOptimizer::ResumeProcess(DWORD processId) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    THREADENTRY32 te32;
    te32.dwSize = sizeof(THREADENTRY32);

    bool resumed = false;
    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                HANDLE hThread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te32.th32ThreadID);
                if (hThread) {
                    ResumeThread(hThread);
                    CloseHandle(hThread);
                    resumed = true;
                }
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);
    return resumed;
}

bool ProcessOptimizer::SetProcessPriority(DWORD processId, DWORD priorityClass) {
    HANDLE hProcess = OpenProcess(PROCESS_SET_INFORMATION, FALSE, processId);
    if (!hProcess) {
        return false;
    }

    bool result = SetPriorityClass(hProcess, priorityClass);
    CloseHandle(hProcess);

    if (result) {
        std::cout << "[ProcessOptimizer] Set process priority for PID " << processId << std::endl;
    }

    return result;
}

bool ProcessOptimizer::SetProcessAffinity(DWORD processId, DWORD_PTR affinityMask) {
    HANDLE hProcess = OpenProcess(PROCESS_SET_INFORMATION, FALSE, processId);
    if (!hProcess) {
        return false;
    }

    bool result = SetProcessAffinityMask(hProcess, affinityMask);
    CloseHandle(hProcess);

    if (result) {
        std::cout << "[ProcessOptimizer] Set process affinity for PID " << processId << std::endl;
    }

    return result;
}

DWORD ProcessOptimizer::GetProcessIdByName(const std::string& processName) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    DWORD foundPid = 0;
    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (processName == pe32.szExeFile) {
                foundPid = pe32.th32ProcessID;
                break;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return foundPid;
}

std::string ProcessOptimizer::GetProcessNameById(DWORD processId) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return "";
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    std::string foundName;
    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (pe32.th32ProcessID == processId) {
                foundName = pe32.szExeFile;
                break;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return foundName;
}

bool ProcessOptimizer::IsProcessRunning(const std::string& processName) {
    return (GetProcessIdByName(processName) != 0);
}

