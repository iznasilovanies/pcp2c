#pragma once

#include <string>
#include <vector>
#include <memory>

// Forward declarations
class CPUOptimizer;
class SystemConfigManager;
class GameConfigManager;

struct HardwareProfile {
    std::string cpuModel;
    std::string cpuArchitecture;
    std::string gpuModel;
    int ramSize;
    int ramSpeed;
    std::vector<int> optimalGameCores;
    std::vector<int> optimalSystemCores;
};

struct OptimizationPlan {
    HardwareProfile hardware;
    std::vector<std::string> processesToSuspend;
    std::unordered_map<std::string, std::string> cpuSettings;
    std::unordered_map<std::string, std::string> gpuSettings;
    std::unordered_map<std::string, std::string> powerSettings;
    std::string generatedConfig;
};

class AutoOptimizer {
public:
    AutoOptimizer();
    ~AutoOptimizer();

    // Main functionality
    bool GenerateOptimalConfig();
    std::string GetGeneratedConfig() const { return generatedConfig_; }

    // Analysis
    bool AnalyzeSystemHardware();
    bool AnalyzeRunningProcesses();

    // Optimization generation
    bool GenerateCPUOptimizations();
    bool GenerateGPUOptimizations();
    bool GeneratePowerPlanOptimizations();
    bool GenerateProcessOptimizations();

    // Configuration building
    std::string BuildSecretTweakGameModeConfig();

    // Getters
    HardwareProfile GetHardwareProfile() const { return hardwareProfile_; }
    OptimizationPlan GetOptimizationPlan() const { return optimizationPlan_; }

private:
    std::unique_ptr<CPUOptimizer> cpuOptimizer_;
    
    HardwareProfile hardwareProfile_;
    OptimizationPlan optimizationPlan_;
    std::string generatedConfig_;

    // Hardware detection
    std::string DetectGPUModel();
    int DetectRAMSize();
    int DetectRAMSpeed();

    // Process analysis
    std::vector<std::string> DetectBackgroundProcesses();
    std::vector<std::string> FilterSafeToSuspend(const std::vector<std::string>& processes);

    // Config generation helpers
    std::string GenerateCPUSection();
    std::string GenerateGPUSection();
    std::string GeneratePowerSection();
    std::string GenerateProcessSection();
};

