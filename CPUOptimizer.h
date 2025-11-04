#pragma once

#include <vector>
#include <string>
#include <windows.h>

enum class CPUArchitecture {
    INTEL_HYBRID,      // Intel with P-cores and E-cores
    AMD_CCD,           // AMD with multiple CCDs
    HOMOGENEOUS,       // Standard homogeneous cores
    UNKNOWN
};

enum class CPUVendor {
    INTEL,
    AMD,
    UNKNOWN
};

struct CPUInfo {
    CPUVendor vendor;
    CPUArchitecture architecture;
    int totalCores;
    int performanceCores;  // P-cores or CCD1 cores
    int efficientCores;    // E-cores or CCD2 cores
    int threadsPerCore;
    int cacheL3Size;       // KB
    bool hasX3D;
    std::string modelName;
};

struct CacheOptimizationSettings {
    bool optimizePrefetcher;
    bool isolateL1L2HotData;
    bool preventCachePollution;
    bool enableX3DOptimizations;
};

class CPUOptimizer {
public:
    CPUOptimizer();
    ~CPUOptimizer();

    // Initialization
    bool Initialize();

    // CPU detection
    static CPUInfo DetectCPU();
    static CPUArchitecture DetectCPUArchitecture();
    static CPUVendor DetectCPUVendor();

    // Core calculation
    static std::vector<int> CalculateOccupiedCores();
    static std::vector<int> CalculateWeakCores();
    static std::vector<int> CalculateGameCores();

    // Architecture-specific calculations
    static std::vector<int> CalculateIntelHybridCores();
    static std::vector<int> CalculateAMDCCDCores();
    static std::vector<int> CalculateHomogeneousCores();

    // Cache optimization
    bool OptimizeCacheForGame(const std::string& gameName);
    bool RestoreCacheSettings();
    
    // Prefetcher management
    bool OptimizePrefetcher();
    bool RestorePrefetcher();

    // IBS monitoring (AMD only)
    bool MonitorIBSLocalDRAMHitRate();

    // X3D optimizations
    bool ApplyX3DOptimizations();

private:
    CPUInfo cpuInfo_;
    CacheOptimizationSettings cacheSettings_;
    bool cacheOptimized_;

    // Helper methods
    static void ExecuteCPUID(int function, int subfunction, int* cpuInfo);
    static int GetCoreCount();
    static int GetThreadCount();
    static std::string GetCPUModelName();
    static bool HasX3DCache();
    
    // Registry operations for cache settings
    bool SetRegistryDWORD(HKEY hKey, const std::string& subKey, const std::string& valueName, DWORD value);
    DWORD GetRegistryDWORD(HKEY hKey, const std::string& subKey, const std::string& valueName);
};

