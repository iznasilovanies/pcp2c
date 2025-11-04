#include "SecretTweakCore.h"
#include "../Security/SecurityManager.h"
#include "../Optimization/ProcessOptimizer.h"
#include "../Optimization/SystemOptimizer.h"
#include "../Monitoring/PerformanceMonitor.h"
#include "../Mode/ModeManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <windows.h>

SecretTweakCore::SecretTweakCore()
    : currentMode_(OperationMode::UserModeOnly)
    , initialized_(false)
    , currentGame_("")
{
    // Initialize all managers
    configManager_ = std::make_unique<ConfigManager>();
    gameConfigManager_ = std::make_unique<GameConfigManager>();
    systemConfigManager_ = std::make_unique<SystemConfigManager>();
    securityManager_ = std::make_unique<SecurityManager>();
}

SecretTweakCore::~SecretTweakCore() {
    Shutdown();
}

bool SecretTweakCore::Initialize() {
    LogStatus("Initializing Secret-Tweak Core...");

    // Initialize security manager first
    if (!securityManager_->Initialize()) {
        LogError("Failed to initialize security manager");
        return false;
    }

    // Load all configurations
    if (!configManager_->LoadAllConfigs()) {
        LogStatus("Configurations not found, creating defaults...");
        if (!CreateDefaultConfigs()) {
            LogError("Failed to create default configurations");
            return false;
        }
        // Try loading again
        if (!configManager_->LoadAllConfigs()) {
            LogError("Failed to load configurations after creating defaults");
            return false;
        }
    }

    // Load game-specific configurations
    if (!gameConfigManager_->Initialize()) {
        LogError("Failed to initialize game config manager");
        return false;
    }

    // Load system configurations
    if (!systemConfigManager_->Initialize()) {
        LogError("Failed to initialize system config manager");
        return false;
    }

    // Setup installation directory and copy external files
    if (!SetupInstallationDirectory()) {
        LogError("Failed to setup installation directory");
        return false;
    }

    // Copy external files (LLC-CERTIFIED-NIP.nip, arsenza.pow) to C:\SecretTweak
    if (!CopyExternalFiles()) {
        LogWarning("Failed to copy some external files (non-critical)");
    }

    // Initialize subsystems
    if (!InitializeSubsystems()) {
        LogError("Failed to initialize subsystems");
        return false;
    }

    initialized_ = true;
    LogStatus("Secret-Tweak Core initialized successfully");
    return true;
}

void SecretTweakCore::Shutdown() {
    if (!initialized_) {
        return;
    }

    LogStatus("Shutting down Secret-Tweak Core...");

    // Restore system if game is running
    if (!currentGame_.empty()) {
        RestoreSystem();
    }

    // Shutdown performance monitor
    if (performanceMonitor_) {
        performanceMonitor_->StopMonitoring();
    }

    // Reset all components
    performanceMonitor_.reset();
    processOptimizer_.reset();
    systemOptimizer_.reset();
    modeManager_.reset();
    
    securityManager_.reset();
    systemConfigManager_.reset();
    gameConfigManager_.reset();
    configManager_.reset();

    initialized_ = false;
    LogStatus("Secret-Tweak Core shut down successfully");
}

bool SecretTweakCore::OptimizeForGame(const std::string& gameName) {
    if (!initialized_) {
        LogError("Core not initialized");
        return false;
    }

    if (gameName.empty()) {
        LogError("Game name cannot be empty");
        return false;
    }

    LogStatus("Optimizing for game: " + gameName);

    // Store current game
    currentGame_ = gameName;

    // Apply game-specific optimizations
    if (!processOptimizer_->OptimizeForGame(gameName, IsKernelModeActive())) {
        LogError("Failed to apply process optimizations for " + gameName);
        return false;
    }

    // Apply system optimizations
    if (!systemOptimizer_->ApplyGameModeSettings()) {
        LogError("Failed to apply system optimizations");
        return false;
    }

    // Start performance monitoring
    if (!performanceMonitor_->StartGameMonitoring(gameName)) {
        LogError("Failed to start performance monitoring");
        // Non-critical, continue
    }

    LogStatus("Game optimization completed for: " + gameName);
    return true;
}

bool SecretTweakCore::RestoreSystem() {
    if (!initialized_) {
        LogError("Core not initialized");
        return false;
    }

    LogStatus("Restoring system to default state...");

    // Stop performance monitoring
    if (performanceMonitor_) {
        performanceMonitor_->StopMonitoring();
    }

    // Restore process optimizations
    if (processOptimizer_) {
        if (!processOptimizer_->RestoreSystem()) {
            LogError("Failed to restore process settings");
            return false;
        }
    }

    // Restore system settings
    if (systemOptimizer_) {
        if (!systemOptimizer_->RestoreDefaults()) {
            LogError("Failed to restore system settings");
            return false;
        }
    }

    currentGame_.clear();
    LogStatus("System restored successfully");
    return true;
}

bool SecretTweakCore::ApplySystemOptimizations() {
    if (!initialized_) {
        LogError("Core not initialized");
        return false;
    }

    LogStatus("Applying system-wide optimizations...");

    if (!systemOptimizer_->ApplySystemOptimizations()) {
        LogError("Failed to apply system optimizations");
        return false;
    }

    LogStatus("System optimizations applied successfully");
    return true;
}

bool SecretTweakCore::SetOperationMode(OperationMode mode) {
    if (!initialized_) {
        LogError("Core not initialized");
        return false;
    }

    if (currentMode_ == mode) {
        LogStatus("Already in requested mode");
        return true;
    }

    LogStatus("Switching operation mode...");

    // Use mode manager to handle the switch
    bool success = false;
    if (mode == OperationMode::UserAndKernelMode) {
        success = modeManager_->SwitchToKernelMode();
    } else {
        success = modeManager_->SwitchToUserMode();
    }

    if (success) {
        currentMode_ = mode;
        LogStatus("Operation mode changed successfully");
    } else {
        LogError("Failed to change operation mode");
    }

    return success;
}

bool SecretTweakCore::InitializeSubsystems() {
    LogStatus("Initializing subsystems...");

    // Initialize mode manager
    modeManager_ = std::make_unique<ModeManager>();
    if (!modeManager_->Initialize()) {
        LogError("Failed to initialize mode manager");
        return false;
    }

    // Determine current operation mode
    auto modeSelection = modeManager_->DetermineOperationMode();
    currentMode_ = modeSelection.useKernelMode ? 
        OperationMode::UserAndKernelMode : OperationMode::UserModeOnly;

    // Initialize process optimizer
    processOptimizer_ = std::make_unique<ProcessOptimizer>(
        gameConfigManager_.get(), 
        securityManager_.get()
    );

    // Initialize system optimizer
    systemOptimizer_ = std::make_unique<SystemOptimizer>(
        systemConfigManager_.get(),
        securityManager_.get()
    );

    // Initialize performance monitor
    performanceMonitor_ = std::make_unique<PerformanceMonitor>();

    LogStatus("Subsystems initialized successfully");
    return true;
}

bool SecretTweakCore::CreateDefaultConfigs() {
    LogStatus("Creating default configuration files...");

    // Create game_priorities.cfg
    if (!gameConfigManager_->CreateDefaultConfig()) {
        LogError("Failed to create default game_priorities.cfg");
        return false;
    }

    // Create system_priorities.cfg
    if (!systemConfigManager_->CreateDefaultConfig()) {
        LogError("Failed to create default system_priorities.cfg");
        return false;
    }

    // Create UserSettings.cfg
    std::ofstream userSettings("UserSettings.cfg");
    if (!userSettings.is_open()) {
        LogError("Failed to create UserSettings.cfg");
        return false;
    }

    userSettings << "[General]\n";
    userSettings << "first_run=true\n";
    userSettings << "theme=dark\n";
    userSettings << "auto_optimize=false\n\n";
    
    userSettings << "[UI]\n";
    userSettings << "accent_color=blue_purple\n";
    userSettings << "animation_speed=normal\n";
    userSettings << "show_tooltips=true\n\n";
    
    userSettings << "[Monitoring]\n";
    userSettings << "enable_fps_monitoring=true\n";
    userSettings << "enable_latency_monitoring=true\n";
    userSettings << "monitoring_interval=1000\n\n";

    userSettings.close();

    LogStatus("Default configuration files created successfully");
    return true;
}

void SecretTweakCore::LogError(const std::string& message) {
    std::cerr << "[ERROR] " << message << std::endl;
    if (onErrorCallback_) {
        onErrorCallback_(message);
    }
}

void SecretTweakCore::LogStatus(const std::string& message) {
    std::cout << "[INFO] " << message << std::endl;
    if (onStatusCallback_) {
        onStatusCallback_(message);
    }
}

void SecretTweakCore::LogWarning(const std::string& message) {
    std::cout << "[WARNING] " << message << std::endl;
}

bool SecretTweakCore::SetupInstallationDirectory() {
    LogStatus("Setting up installation directory...");

    const std::string installDir = "C:\\SecretTweak";

    // Create installation directory if it doesn't exist
    if (!std::filesystem::exists(installDir)) {
        try {
            std::filesystem::create_directories(installDir);
            LogStatus("Created installation directory: " + installDir);
        } catch (const std::exception& e) {
            LogError("Failed to create installation directory: " + std::string(e.what()));
            return false;
        }
    }

    return true;
}

bool SecretTweakCore::CopyExternalFiles() {
    LogStatus("Copying external files to installation directory...");

    const std::string installDir = "C:\\SecretTweak";
    const std::vector<std::string> externalFiles = {
        "LLC-CERTIFIED-NIP.nip",
        "arsenza.pow"
    };

    bool allCopied = true;

    for (const auto& fileName : externalFiles) {
        // Check if file exists in current directory
        if (!std::filesystem::exists(fileName)) {
            LogWarning("External file not found: " + fileName + " (skipping)");
            continue;
        }

        std::string destPath = installDir + "\\" + fileName;

        // Check if file already exists in destination
        if (std::filesystem::exists(destPath)) {
            LogStatus("File already exists in destination: " + fileName + " (skipping)");
            // Delete source file after verifying copy exists
            try {
                std::filesystem::remove(fileName);
                LogStatus("Removed source file: " + fileName);
            } catch (const std::exception& e) {
                LogWarning("Failed to remove source file: " + fileName + " - " + e.what());
            }
            continue;
        }

        // Copy file to installation directory
        try {
            std::filesystem::copy_file(fileName, destPath, 
                std::filesystem::copy_options::overwrite_existing);
            LogStatus("Copied: " + fileName + " -> " + destPath);

            // Delete source file after successful copy
            try {
                std::filesystem::remove(fileName);
                LogStatus("Removed source file: " + fileName);
            } catch (const std::exception& e) {
                LogWarning("Failed to remove source file: " + fileName + " - " + e.what());
                allCopied = false;
            }
        } catch (const std::exception& e) {
            LogError("Failed to copy file: " + fileName + " - " + e.what());
            allCopied = false;
        }
    }

    return allCopied;
}

