#pragma once

#include <memory>
#include <string>
#include <functional>
#include "../Config/ConfigManager.h"
#include "../Config/GameConfigManager.h"
#include "../Config/SystemConfigManager.h"

// Forward declarations
class ModeManager;
class ProcessOptimizer;
class SystemOptimizer;
class PerformanceMonitor;
class SecurityManager;

enum class OperationMode {
    UserModeOnly,
    UserAndKernelMode
};

class SecretTweakCore {
public:
    SecretTweakCore();
    ~SecretTweakCore();

    // Initialization
    bool Initialize();
    void Shutdown();

    // Game optimization
    bool OptimizeForGame(const std::string& gameName);
    bool RestoreSystem();

    // System optimization
    bool ApplySystemOptimizations();

    // Mode management
    OperationMode GetCurrentMode() const { return currentMode_; }
    bool SetOperationMode(OperationMode mode);

    // Configuration
    ConfigManager& GetConfigManager() { return *configManager_; }
    GameConfigManager& GetGameConfigManager() { return *gameConfigManager_; }
    SystemConfigManager& GetSystemConfigManager() { return *systemConfigManager_; }

    // Status
    bool IsInitialized() const { return initialized_; }
    bool IsKernelModeActive() const { return currentMode_ == OperationMode::UserAndKernelMode; }

    // Callbacks
    void SetOnErrorCallback(std::function<void(const std::string&)> callback) { 
        onErrorCallback_ = callback; 
    }
    void SetOnStatusCallback(std::function<void(const std::string&)> callback) { 
        onStatusCallback_ = callback; 
    }

private:
    // Core components
    std::unique_ptr<ConfigManager> configManager_;
    std::unique_ptr<GameConfigManager> gameConfigManager_;
    std::unique_ptr<SystemConfigManager> systemConfigManager_;
    std::unique_ptr<SecurityManager> securityManager_;

    // Optimizers (forward declarations handled by pointers)
    std::unique_ptr<ProcessOptimizer> processOptimizer_;
    std::unique_ptr<SystemOptimizer> systemOptimizer_;
    std::unique_ptr<PerformanceMonitor> performanceMonitor_;
    std::unique_ptr<ModeManager> modeManager_;

    // State
    OperationMode currentMode_;
    bool initialized_;
    std::string currentGame_;

    // Callbacks
    std::function<void(const std::string&)> onErrorCallback_;
    std::function<void(const std::string&)> onStatusCallback_;

    // Helper methods
    bool InitializeSubsystems();
    bool CreateDefaultConfigs();
    bool SetupInstallationDirectory();
    bool CopyExternalFiles();
    void LogError(const std::string& message);
    void LogStatus(const std::string& message);
    void LogWarning(const std::string& message);
};

