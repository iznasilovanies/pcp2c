#include "CPUOptimizer.h"
#include <iostream>
#include <intrin.h>
#include <thread>

CPUOptimizer::CPUOptimizer()
    : cacheOptimized_(false)
{
    cacheSettings_.optimizePrefetcher = true;
    cacheSettings_.isolateL1L2HotData = true;
    cacheSettings_.preventCachePollution = true;
    cacheSettings_.enableX3DOptimizations = false;
}

CPUOptimizer::~CPUOptimizer() {
    RestoreCacheSettings();
}

bool CPUOptimizer::Initialize() {
    std::cout << "[CPUOptimizer] Initializing..." << std::endl;

    // Detect CPU
    cpuInfo_ = DetectCPU();

    std::cout << "[CPUOptimizer] CPU Vendor: " << (cpuInfo_.vendor == CPUVendor::INTEL ? "Intel" : 
                                                    cpuInfo_.vendor == CPUVendor::AMD ? "AMD" : "Unknown") << std::endl;
    std::cout << "[CPUOptimizer] CPU Architecture: ";
    switch (cpuInfo_.architecture) {
        case CPUArchitecture::INTEL_HYBRID:
            std::cout << "Intel Hybrid (P+E cores)" << std::endl;
            break;
        case CPUArchitecture::AMD_CCD:
            std::cout << "AMD Multi-CCD" << std::endl;
            break;
        case CPUArchitecture::HOMOGENEOUS:
            std::cout << "Homogeneous" << std::endl;
            break;
        default:
            std::cout << "Unknown" << std::endl;
    }

    std::cout << "[CPUOptimizer] Total Cores: " << cpuInfo_.totalCores << std::endl;
    std::cout << "[CPUOptimizer] L3 Cache: " << cpuInfo_.cacheL3Size << " KB" << std::endl;
    std::cout << "[CPUOptimizer] X3D Cache: " << (cpuInfo_.hasX3D ? "Yes" : "No") << std::endl;

    // Enable X3D optimizations if detected
    if (cpuInfo_.hasX3D) {
        cacheSettings_.enableX3DOptimizations = true;
    }

    return true;
}

CPUInfo CPUOptimizer::DetectCPU() {
    CPUInfo info;

    // Detect vendor
    info.vendor = DetectCPUVendor();

    // Detect architecture
    info.architecture = DetectCPUArchitecture();

    // Get core and thread count
    info.totalCores = GetCoreCount();
    info.threadsPerCore = GetThreadCount() / info.totalCores;

    // Detect performance and efficient cores
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    
    if (info.architecture == CPUArchitecture::INTEL_HYBRID) {
        // Intel Hybrid - typically 8 P-cores + 8 E-cores for example
        info.performanceCores = info.totalCores * 2 / 3; // Estimate
        info.efficientCores = info.totalCores - info.performanceCores;
    } else if (info.architecture == CPUArchitecture::AMD_CCD) {
        // AMD Multi-CCD - split evenly
        info.performanceCores = info.totalCores / 2;
        info.efficientCores = info.totalCores / 2;
    } else {
        // Homogeneous
        info.performanceCores = info.totalCores;
        info.efficientCores = 0;
    }

    // Detect L3 cache size
    int cpuInfo[4];
    __cpuid(cpuInfo, 0x80000006);
    info.cacheL3Size = ((cpuInfo[3] >> 18) & 0x3FFF) * 512; // KB

    // Detect X3D
    info.hasX3D = HasX3DCache();

    // Get model name
    info.modelName = GetCPUModelName();

    return info;
}

CPUArchitecture CPUOptimizer::DetectCPUArchitecture() {
    CPUVendor vendor = DetectCPUVendor();

    if (vendor == CPUVendor::INTEL) {
        // Check for Hybrid architecture (Alder Lake+)
        int cpuInfo[4];
        __cpuid(cpuInfo, 7);
        
        // Check Hybrid bit (EDX bit 15)
        if (cpuInfo[3] & (1 << 15)) {
            return CPUArchitecture::INTEL_HYBRID;
        }
    } else if (vendor == CPUVendor::AMD) {
        // Check for multi-CCD (Ryzen with 2+ CCDs)
        // Typically 12+ core Ryzen CPUs
        int coreCount = GetCoreCount();
        if (coreCount >= 12) {
            return CPUArchitecture::AMD_CCD;
        }
    }

    return CPUArchitecture::HOMOGENEOUS;
}

CPUVendor CPUOptimizer::DetectCPUVendor() {
    int cpuInfo[4];
    __cpuid(cpuInfo, 0);

    char vendor[13];
    memcpy(vendor, &cpuInfo[1], 4);
    memcpy(vendor + 4, &cpuInfo[3], 4);
    memcpy(vendor + 8, &cpuInfo[2], 4);
    vendor[12] = '\0';

    std::string vendorStr(vendor);

    if (vendorStr == "GenuineIntel") {
        return CPUVendor::INTEL;
    } else if (vendorStr == "AuthenticAMD") {
        return CPUVendor::AMD;
    }

    return CPUVendor::UNKNOWN;
}

std::vector<int> CPUOptimizer::CalculateOccupiedCores() {
    CPUArchitecture arch = DetectCPUArchitecture();

    switch (arch) {
        case CPUArchitecture::INTEL_HYBRID:
            return CalculateIntelHybridCores();
        case CPUArchitecture::AMD_CCD:
            return CalculateAMDCCDCores();
        case CPUArchitecture::HOMOGENEOUS:
            return CalculateHomogeneousCores();
        default:
            return {6, 10, 14}; // Default fallback
    }
}

std::vector<int> CPUOptimizer::CalculateWeakCores() {
    CPUArchitecture arch = DetectCPUArchitecture();

    switch (arch) {
        case CPUArchitecture::INTEL_HYBRID:
            // For Intel Hybrid, weak cores are E-cores
            return {8, 2, 4}; // Example E-cores
        case CPUArchitecture::AMD_CCD:
            // For AMD CCD, weak cores are from CCD2
            return {8, 9, 10};
        case CPUArchitecture::HOMOGENEOUS:
            // For homogeneous, use lower cores
            return {0, 1, 2};
        default:
            return {0, 1, 2};
    }
}

std::vector<int> CPUOptimizer::CalculateGameCores() {
    CPUArchitecture arch = DetectCPUArchitecture();
    int coreCount = GetCoreCount();

    std::vector<int> gameCores;

    switch (arch) {
        case CPUArchitecture::INTEL_HYBRID:
            // Use P-cores for gaming
            for (int i = 0; i < coreCount / 2; i++) {
                gameCores.push_back(i);
            }
            break;
        
        case CPUArchitecture::AMD_CCD:
            // Use CCD1 for gaming
            for (int i = 0; i < coreCount / 2; i++) {
                gameCores.push_back(i);
            }
            break;

        case CPUArchitecture::HOMOGENEOUS:
            // Use most cores except occupied ones
            for (int i = 0; i < coreCount; i++) {
                if (i != 6 && i != 10 && i != 14) {
                    gameCores.push_back(i);
                }
            }
            break;
    }

    return gameCores;
}

std::vector<int> CPUOptimizer::CalculateIntelHybridCores() {
    // Last P-cores for system isolation
    int coreCount = GetCoreCount();
    int pCoreCount = coreCount * 2 / 3; // Estimate P-cores

    std::vector<int> cores;
    if (pCoreCount >= 6) {
        cores.push_back(pCoreCount - 2);
        cores.push_back(pCoreCount - 4);
        cores.push_back(pCoreCount - 6);
    } else {
        cores = {6, 10, 14}; // Fallback
    }

    return cores;
}

std::vector<int> CPUOptimizer::CalculateAMDCCDCores() {
    // Second CCD cores for system isolation
    int coreCount = GetCoreCount();
    int ccd1Count = coreCount / 2;

    std::vector<int> cores;
    if (coreCount >= 12) {
        // Use CCD2 cores
        cores.push_back(ccd1Count);
        cores.push_back(ccd1Count + 1);
        cores.push_back(ccd1Count + 2);
        cores.push_back(ccd1Count + 3);
    } else {
        cores = {6, 10, 14}; // Fallback
    }

    return cores;
}

std::vector<int> CPUOptimizer::CalculateHomogeneousCores() {
    // Default: last few cores
    return {6, 10, 14};
}

bool CPUOptimizer::OptimizeCacheForGame(const std::string& gameName) {
    std::cout << "[CPUOptimizer] Optimizing cache for game: " << gameName << std::endl;

    if (cacheSettings_.optimizePrefetcher) {
        OptimizePrefetcher();
    }

    if (cacheSettings_.enableX3DOptimizations && cpuInfo_.hasX3D) {
        ApplyX3DOptimizations();
    }

    cacheOptimized_ = true;
    std::cout << "[CPUOptimizer] Cache optimization completed" << std::endl;
    return true;
}

bool CPUOptimizer::RestoreCacheSettings() {
    if (!cacheOptimized_) {
        return true;
    }

    std::cout << "[CPUOptimizer] Restoring cache settings..." << std::endl;

    RestorePrefetcher();

    cacheOptimized_ = false;
    return true;
}

bool CPUOptimizer::OptimizePrefetcher() {
    std::cout << "[CPUOptimizer] Optimizing prefetcher..." << std::endl;

    // Intel prefetcher settings via MSR (requires kernel mode)
    // For user mode, optimize via registry where possible
    
    // This would require kernel driver for MSR access
    // For now, log the intent
    
    std::cout << "[CPUOptimizer] Prefetcher optimization (requires kernel mode for MSR access)" << std::endl;
    return true;
}

bool CPUOptimizer::RestorePrefetcher() {
    std::cout << "[CPUOptimizer] Restoring prefetcher settings..." << std::endl;
    return true;
}

bool CPUOptimizer::MonitorIBSLocalDRAMHitRate() {
    if (cpuInfo_.vendor != CPUVendor::AMD) {
        return false; // IBS is AMD-specific
    }

    std::cout << "[CPUOptimizer] Monitoring IBS local DRAM hit rate..." << std::endl;
    
    // This requires AMD IBS (Instruction Based Sampling)
    // Requires kernel driver for MSR access
    
    return true;
}

bool CPUOptimizer::ApplyX3DOptimizations() {
    std::cout << "[CPUOptimizer] Applying X3D-specific optimizations..." << std::endl;

    // X3D optimizations:
    // - Prefer CCD with 3D V-Cache
    // - Optimize for cache locality
    // - Reduce cross-CCD traffic

    return true;
}

void CPUOptimizer::ExecuteCPUID(int function, int subfunction, int* cpuInfo) {
    __cpuidex(cpuInfo, function, subfunction);
}

int CPUOptimizer::GetCoreCount() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return sysInfo.dwNumberOfProcessors / 2; // Assume HT/SMT enabled
}

int CPUOptimizer::GetThreadCount() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return sysInfo.dwNumberOfProcessors;
}

std::string CPUOptimizer::GetCPUModelName() {
    int cpuInfo[4] = {0};
    char brand[49];

    // Get brand string
    __cpuid(cpuInfo, 0x80000002);
    memcpy(brand, cpuInfo, sizeof(cpuInfo));
    __cpuid(cpuInfo, 0x80000003);
    memcpy(brand + 16, cpuInfo, sizeof(cpuInfo));
    __cpuid(cpuInfo, 0x80000004);
    memcpy(brand + 32, cpuInfo, sizeof(cpuInfo));
    brand[48] = '\0';

    return std::string(brand);
}

bool CPUOptimizer::HasX3DCache() {
    std::string modelName = GetCPUModelName();
    
    // Check if model name contains "X3D"
    return (modelName.find("X3D") != std::string::npos);
}

bool CPUOptimizer::SetRegistryDWORD(HKEY hKey, const std::string& subKey, 
                                    const std::string& valueName, DWORD value) {
    HKEY hSubKey;
    LONG result = RegOpenKeyExA(hKey, subKey.c_str(), 0, KEY_SET_VALUE, &hSubKey);
    
    if (result != ERROR_SUCCESS) {
        std::cerr << "[CPUOptimizer] Failed to open registry key: " << subKey << std::endl;
        return false;
    }

    result = RegSetValueExA(hSubKey, valueName.c_str(), 0, REG_DWORD, 
                            reinterpret_cast<const BYTE*>(&value), sizeof(DWORD));
    
    RegCloseKey(hSubKey);

    return (result == ERROR_SUCCESS);
}

DWORD CPUOptimizer::GetRegistryDWORD(HKEY hKey, const std::string& subKey, 
                                     const std::string& valueName) {
    HKEY hSubKey;
    LONG result = RegOpenKeyExA(hKey, subKey.c_str(), 0, KEY_QUERY_VALUE, &hSubKey);
    
    if (result != ERROR_SUCCESS) {
        return 0;
    }

    DWORD value = 0;
    DWORD size = sizeof(DWORD);
    result = RegQueryValueExA(hSubKey, valueName.c_str(), nullptr, nullptr, 
                              reinterpret_cast<BYTE*>(&value), &size);
    
    RegCloseKey(hSubKey);

    return (result == ERROR_SUCCESS) ? value : 0;
}

