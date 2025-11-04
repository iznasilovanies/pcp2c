#include "ModeManager.h"
#include "TestSignManager.h"
#include "../Kernel/KernelCommManager.h"
#include <iostream>

ModeManager::ModeManager()
    : currentMode_(OperationMode::UserModeOnly)
    , initialized_(false)
{
    testSignManager_ = std::make_unique<TestSignManager>();
    kernelCommManager_ = std::make_unique<KernelCommManager>();
}

ModeManager::~ModeManager() = default;

bool ModeManager::Initialize() {
    std::cout << "[ModeManager] Initializing..." << std::endl;

    // Check current system status
    bool testSigningEnabled = testSignManager_->IsTestSigningEnabled();
    bool driverLoaded = testSignManager_->IsDriverLoaded();

    if (testSigningEnabled && driverLoaded) {
        // Try to connect to kernel driver
        if (kernelCommManager_->Initialize()) {
            currentMode_ = OperationMode::UserAndKernelMode;
            std::cout << "[ModeManager] Kernel mode active" << std::endl;
        } else {
            currentMode_ = OperationMode::UserModeOnly;
            std::cout << "[ModeManager] Kernel mode available but driver not connected" << std::endl;
        }
    } else {
        currentMode_ = OperationMode::UserModeOnly;
        std::cout << "[ModeManager] User mode only" << std::endl;
    }

    initialized_ = true;
    return true;
}

ModeSelectionResult ModeManager::DetermineOperationMode() {
    ModeSelectionResult result;
    
    // Check test signing status
    result.testSigningEnabled = testSignManager_->IsTestSigningEnabled();
    
    // Check if driver is loaded
    result.driverInstalled = testSignManager_->IsDriverLoaded();

    // Determine if kernel mode can be used
    if (result.testSigningEnabled && result.driverInstalled) {
        result.useKernelMode = true;
        result.requiresReboot = false;
        result.statusMessage = "Kernel mode ready";
        result.userAcceptedRisks = true;
    } else if (result.testSigningEnabled && !result.driverInstalled) {
        // Test signing is on, but driver not installed
        // We can install driver without reboot
        result.useKernelMode = false;
        result.requiresReboot = false;
        result.statusMessage = "Driver needs installation";
        result.userAcceptedRisks = false;
    } else {
        // Test signing is off
        result.useKernelMode = false;
        result.requiresReboot = true;
        result.statusMessage = "Test signing required";
        result.userAcceptedRisks = false;
    }

    return result;
}

ModeSelectionResult ModeManager::ShowModeSelectionWizard() {
    ModeSelectionResult result = DetermineOperationMode();
    
    // This would show ImGui dialog
    // For now, return the determined mode
    std::cout << "[ModeManager] Mode selection wizard" << std::endl;
    std::cout << "[ModeManager] Test Signing: " << (result.testSigningEnabled ? "ON" : "OFF") << std::endl;
    std::cout << "[ModeManager] Driver: " << (result.driverInstalled ? "LOADED" : "NOT LOADED") << std::endl;
    
    return result;
}

bool ModeManager::ApplySelectedMode(const ModeSelectionResult& selection) {
    std::cout << "[ModeManager] Applying selected mode..." << std::endl;

    if (selection.useKernelMode) {
        return SwitchToKernelMode();
    } else {
        return SwitchToUserMode();
    }
}

bool ModeManager::SwitchToKernelMode() {
    std::cout << "[ModeManager] Switching to kernel mode..." << std::endl;

    // Validate requirements
    if (!ValidateKernelModeRequirements()) {
        std::cerr << "[ModeManager] Kernel mode requirements not met" << std::endl;
        return false;
    }

    // Check test signing
    if (!testSignManager_->IsTestSigningEnabled()) {
        std::cout << "[ModeManager] Enabling test signing..." << std::endl;
        if (!testSignManager_->EnableTestSigning()) {
            std::cerr << "[ModeManager] Failed to enable test signing" << std::endl;
            return false;
        }

        std::cout << "[ModeManager] Test signing enabled - reboot required" << std::endl;
        return false; // Requires reboot
    }

    // Install driver if not loaded
    if (!testSignManager_->IsDriverLoaded()) {
        std::cout << "[ModeManager] Installing kernel driver..." << std::endl;
        if (!InstallKernelDriver()) {
            std::cerr << "[ModeManager] Failed to install kernel driver" << std::endl;
            return false;
        }
    }

    // Initialize kernel communication
    if (!kernelCommManager_->Initialize()) {
        std::cerr << "[ModeManager] Failed to initialize kernel communication" << std::endl;
        return false;
    }

    currentMode_ = OperationMode::UserAndKernelMode;
    std::cout << "[ModeManager] Kernel mode activated successfully" << std::endl;
    return true;
}

bool ModeManager::SwitchToUserMode() {
    std::cout << "[ModeManager] Switching to user mode..." << std::endl;

    // Shutdown kernel communication if active
    if (kernelCommManager_) {
        kernelCommManager_->Shutdown();
    }

    currentMode_ = OperationMode::UserModeOnly;
    std::cout << "[ModeManager] User mode activated successfully" << std::endl;
    return true;
}

bool ModeManager::IsTestSigningEnabled() const {
    return testSignManager_->IsTestSigningEnabled();
}

bool ModeManager::IsDriverLoaded() const {
    return testSignManager_->IsDriverLoaded();
}

bool ModeManager::ShowKernelModeBenefits() {
    std::cout << "\n=== KERNEL MODE BENEFITS ===\n";
    std::cout << "✅ Access to protected threads (System, CSRSS)\n";
    std::cout << "✅ Kernel variable manipulation\n";
    std::cout << "✅ Maximum performance optimization\n";
    std::cout << "✅ IRQ affinity optimization\n";
    std::cout << "✅ Core isolation at kernel level\n";
    std::cout << "\n⚠️  REQUIREMENTS:\n";
    std::cout << "- Test signing must be enabled\n";
    std::cout << "- Reboot required\n";
    std::cout << "- Driver installation (automatic)\n";
    std::cout << "============================\n\n";
    return true;
}

bool ModeManager::ShowTestSigningWarning() {
    std::cout << "\n=== TEST SIGNING WARNING ===\n";
    std::cout << "⚠️  Test signing allows loading of unsigned/test-signed drivers\n";
    std::cout << "⚠️  Only enable if you understand the security implications\n";
    std::cout << "⚠️  Reboot is required after enabling\n";
    std::cout << "\nCommand to enable: bcdedit /set testsigning on\n";
    std::cout << "Command to disable: bcdedit /set testsigning off\n";
    std::cout << "============================\n\n";
    return true;
}

bool ModeManager::ShowKernelModeDialog() {
    std::cout << "\n=== KERNEL MODE SETUP ===\n";
    
    bool testSigning = testSignManager_->IsTestSigningEnabled();
    bool driverLoaded = testSignManager_->IsDriverLoaded();

    std::cout << "Test Signing: " << (testSigning ? "✅ ON" : "❌ OFF") << "\n";
    std::cout << "Driver Status: " << (driverLoaded ? "✅ LOADED" : "❌ NOT LOADED") << "\n";

    if (!testSigning) {
        std::cout << "\n⚠️  Test signing is required for kernel mode\n";
        std::cout << "The program will enable it automatically\n";
        std::cout << "Reboot will be required\n";
    }

    if (testSigning && !driverLoaded) {
        std::cout << "\n✅ Test signing is enabled\n";
        std::cout << "The program will install the driver automatically\n";
        std::cout << "No reboot required\n";
    }

    if (testSigning && driverLoaded) {
        std::cout << "\n✅ Kernel mode is ready!\n";
        std::cout << "Driver is loaded and operational\n";
    }

    std::cout << "========================\n\n";
    return true;
}

bool ModeManager::InstallKernelDriver() {
    std::cout << "[ModeManager] Installing kernel driver..." << std::endl;

    // Delegate to TestSignManager
    if (!testSignManager_->InstallDriver("SecretTweak-KM.sys")) {
        std::cerr << "[ModeManager] Driver installation failed" << std::endl;
        return false;
    }

    std::cout << "[ModeManager] Driver installed successfully" << std::endl;
    return true;
}

bool ModeManager::UninstallKernelDriver() {
    std::cout << "[ModeManager] Uninstalling kernel driver..." << std::endl;

    if (!testSignManager_->UninstallDriver()) {
        std::cerr << "[ModeManager] Driver uninstallation failed" << std::endl;
        return false;
    }

    std::cout << "[ModeManager] Driver uninstalled successfully" << std::endl;
    return true;
}

bool ModeManager::EnableTestSigning() {
    return testSignManager_->EnableTestSigning();
}

bool ModeManager::ValidateKernelModeRequirements() {
    // Check if running as administrator
    // This is a simplified check - in production, use proper Windows API
    
    std::cout << "[ModeManager] Validating kernel mode requirements..." << std::endl;
    
    // TODO: Add proper admin check using Windows API
    // For now, assume we have admin rights if we got this far
    
    return true;
}

