#pragma once

#include <string>
#include <vector>
#include <windows.h>
#include "../Config/GameConfigManager.h"

struct ThreadInfo {
    DWORD threadId;
    std::string threadName;
    int basePriority;
    DWORD_PTR affinityMask;
    HANDLE threadHandle;
};

// Game thread patterns for auto-detection
static const std::vector<std::string> GAME_THREAD_PATTERNS = {
    "GameThread",
    "RenderThread", 
    "RHIThread",
    "WindowsRawInputThread",
    "PhysicsThread",
    "AudioThread",
    "NetworkThread",
    "FileIOThread"
};

class ThreadOptimizer {
public:
    ThreadOptimizer();
    ~ThreadOptimizer();

    // Main optimization
    bool OptimizeGameThreads(DWORD processId, const GameProfileConfig& gameProfile);

    // Thread detection
    std::vector<ThreadInfo> DetectGameThreads(DWORD processId);
    ThreadInfo GetThreadDetails(DWORD threadId);
    
    // Thread operations
    bool ApplyThreadAffinity(DWORD threadId, DWORD_PTR affinityMask);
    bool SetThreadPriority(DWORD threadId, int priority);
    bool SetThreadIdealProcessor(DWORD threadId, DWORD idealProcessor);

    // Pattern matching
    bool IsGameThread(const std::string& threadName);

private:
    // Helper methods
    std::string GetThreadName(DWORD threadId);
    DWORD_PTR CalculateAffinityMask(const std::string& affinityPreset);
    int ConvertPriorityString(const std::string& priorityStr);
    
    // Affinity presets
    DWORD_PTR GetECoresAffinity();
    DWORD_PTR GetCCD1Affinity();
    DWORD_PTR GetCCD2Affinity();
    DWORD_PTR GetAutoAffinity();
};

