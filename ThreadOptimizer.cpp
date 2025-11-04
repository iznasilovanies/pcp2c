#include "ThreadOptimizer.h"
#include <iostream>
#include <tlhelp32.h>
#include <algorithm>

ThreadOptimizer::ThreadOptimizer() = default;
ThreadOptimizer::~ThreadOptimizer() = default;

bool ThreadOptimizer::OptimizeGameThreads(DWORD processId, const GameProfileConfig& gameProfile) {
    std::cout << "[ThreadOptimizer] Optimizing threads for PID " << processId << std::endl;

    // Detect all game threads
    std::vector<ThreadInfo> gameThreads = DetectGameThreads(processId);
    
    if (gameThreads.empty()) {
        std::cerr << "[ThreadOptimizer] No game threads detected" << std::endl;
        return false;
    }

    std::cout << "[ThreadOptimizer] Detected " << gameThreads.size() << " game threads" << std::endl;

    // Apply configurations from profile
    for (const auto& threadConfig : gameProfile.threadConfigs) {
        // Find matching thread
        for (const auto& thread : gameThreads) {
            if (thread.threadName.find(threadConfig.threadName) != std::string::npos) {
                std::cout << "[ThreadOptimizer] Optimizing thread: " << thread.threadName << std::endl;

                // Apply priority
                int priority = ConvertPriorityString(threadConfig.priority);
                if (!SetThreadPriority(thread.threadId, priority)) {
                    std::cerr << "[ThreadOptimizer] Failed to set priority for " << thread.threadName << std::endl;
                }

                // Apply affinity
                DWORD_PTR affinity = CalculateAffinityMask(threadConfig.affinity);
                if (affinity != 0) {
                    if (!ApplyThreadAffinity(thread.threadId, affinity)) {
                        std::cerr << "[ThreadOptimizer] Failed to set affinity for " << thread.threadName << std::endl;
                    }
                }
            }
        }
    }

    std::cout << "[ThreadOptimizer] Thread optimization completed" << std::endl;
    return true;
}

std::vector<ThreadInfo> ThreadOptimizer::DetectGameThreads(DWORD processId) {
    std::vector<ThreadInfo> gameThreads;

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return gameThreads;
    }

    THREADENTRY32 te32;
    te32.dwSize = sizeof(THREADENTRY32);

    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                ThreadInfo info = GetThreadDetails(te32.th32ThreadID);
                
                // Check if this is a game thread
                if (IsGameThread(info.threadName)) {
                    gameThreads.push_back(info);
                    std::cout << "[ThreadOptimizer] Found game thread: " << info.threadName << std::endl;
                }
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);
    return gameThreads;
}

ThreadInfo ThreadOptimizer::GetThreadDetails(DWORD threadId) {
    ThreadInfo info;
    info.threadId = threadId;
    info.threadName = GetThreadName(threadId);
    info.basePriority = THREAD_PRIORITY_NORMAL;
    info.affinityMask = 0;

    info.threadHandle = OpenThread(THREAD_ALL_ACCESS, FALSE, threadId);
    if (info.threadHandle) {
        info.basePriority = GetThreadPriority(info.threadHandle);
    }

    return info;
}

bool ThreadOptimizer::ApplyThreadAffinity(DWORD threadId, DWORD_PTR affinityMask) {
    HANDLE hThread = OpenThread(THREAD_SET_INFORMATION | THREAD_QUERY_INFORMATION, FALSE, threadId);
    if (!hThread) {
        return false;
    }

    DWORD_PTR previousAffinity = SetThreadAffinityMask(hThread, affinityMask);
    CloseHandle(hThread);

    if (previousAffinity == 0) {
        return false;
    }

    std::cout << "[ThreadOptimizer] Set thread " << threadId << " affinity to 0x" 
              << std::hex << affinityMask << std::dec << std::endl;
    return true;
}

bool ThreadOptimizer::SetThreadPriority(DWORD threadId, int priority) {
    HANDLE hThread = OpenThread(THREAD_SET_INFORMATION, FALSE, threadId);
    if (!hThread) {
        return false;
    }

    bool result = ::SetThreadPriority(hThread, priority);
    CloseHandle(hThread);

    if (result) {
        std::cout << "[ThreadOptimizer] Set thread " << threadId << " priority to " << priority << std::endl;
    }

    return result;
}

bool ThreadOptimizer::SetThreadIdealProcessor(DWORD threadId, DWORD idealProcessor) {
    HANDLE hThread = OpenThread(THREAD_SET_INFORMATION, FALSE, threadId);
    if (!hThread) {
        return false;
    }

    DWORD previous = ::SetThreadIdealProcessor(hThread, idealProcessor);
    CloseHandle(hThread);

    return (previous != (DWORD)-1);
}

bool ThreadOptimizer::IsGameThread(const std::string& threadName) {
    if (threadName.empty()) {
        return false;
    }

    // Check against known game thread patterns
    for (const auto& pattern : GAME_THREAD_PATTERNS) {
        if (threadName.find(pattern) != std::string::npos) {
            return true;
        }
    }

    return false;
}

std::string ThreadOptimizer::GetThreadName(DWORD threadId) {
    // Windows doesn't provide a direct API to get thread names easily
    // This would require using NtQueryInformationThread or similar
    // For now, return a placeholder that indicates we need the real implementation
    
    // In production, use:
    // - NtQueryInformationThread with ThreadNameInformation
    // - Or read thread description from PDB symbols
    // - Or hook CreateThread to track names
    
    return "Thread_" + std::to_string(threadId);
}

DWORD_PTR ThreadOptimizer::CalculateAffinityMask(const std::string& affinityPreset) {
    if (affinityPreset == "ecores") {
        return GetECoresAffinity();
    } else if (affinityPreset == "ccd1") {
        return GetCCD1Affinity();
    } else if (affinityPreset == "ccd2") {
        return GetCCD2Affinity();
    } else if (affinityPreset == "auto" || affinityPreset == "[auto]" || affinityPreset == "{auto}") {
        return GetAutoAffinity();
    }

    // Try to parse as hex number
    try {
        return std::stoull(affinityPreset, nullptr, 16);
    } catch (...) {
        return 0; // Invalid affinity
    }
}

int ThreadOptimizer::ConvertPriorityString(const std::string& priorityStr) {
    if (priorityStr == "highest" || priorityStr == "time_critical") {
        return THREAD_PRIORITY_TIME_CRITICAL;
    } else if (priorityStr == "high") {
        return THREAD_PRIORITY_HIGHEST;
    } else if (priorityStr == "above_normal") {
        return THREAD_PRIORITY_ABOVE_NORMAL;
    } else if (priorityStr == "normal") {
        return THREAD_PRIORITY_NORMAL;
    } else if (priorityStr == "below_normal") {
        return THREAD_PRIORITY_BELOW_NORMAL;
    } else if (priorityStr == "low") {
        return THREAD_PRIORITY_LOWEST;
    }

    return THREAD_PRIORITY_NORMAL;
}

DWORD_PTR ThreadOptimizer::GetECoresAffinity() {
    // Example: E-cores typically on higher core numbers in Intel Hybrid
    // This should detect actual E-cores via CPUID
    return 0xFF00; // Cores 8-15 as example
}

DWORD_PTR ThreadOptimizer::GetCCD1Affinity() {
    // First CCD on AMD systems
    return 0x000F; // Cores 0-3
}

DWORD_PTR ThreadOptimizer::GetCCD2Affinity() {
    // Second CCD on AMD systems
    return 0x00F0; // Cores 4-7
}

DWORD_PTR ThreadOptimizer::GetAutoAffinity() {
    // Auto-detect best cores for gaming
    // For now, return all cores
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    
    DWORD_PTR mask = 0;
    for (DWORD i = 0; i < sysInfo.dwNumberOfProcessors; i++) {
        mask |= (1ULL << i);
    }
    
    return mask;
}

