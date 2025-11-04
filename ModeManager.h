#pragma once

#include <string>
#include <memory>

// Forward declaration
class TestSignManager;
class KernelCommManager;

struct ModeSelectionResult {
    bool useKernelMode;
    bool testSigningEnabled;
    bool requiresReboot;
    std::string statusMessage;
    bool userAcceptedRisks;
    bool driverInstalled;
};

enum class OperationMode {
    UserModeOnly,
    UserAndKernelMode
};

class ModeManager {
public:
    ModeManager();
    ~ModeManager();

    // Initialization
    bool Initialize();

    // Mode detection and selection
    ModeSelectionResult DetermineOperationMode();
    ModeSelectionResult ShowModeSelectionWizard();
    bool ApplySelectedMode(const ModeSelectionResult& selection);

    // Mode switching
    bool SwitchToKernelMode();
    bool SwitchToUserMode();

    // Status queries
    bool IsKernelModeActive() const { return currentMode_ == OperationMode::UserAndKernelMode; }
    bool IsTestSigningEnabled() const;
    bool IsDriverLoaded() const;
    OperationMode GetCurrentMode() const { return currentMode_; }

    // UI helpers
    bool ShowKernelModeBenefits();
    bool ShowTestSigningWarning();
    bool ShowKernelModeDialog();

private:
    std::unique_ptr<TestSignManager> testSignManager_;
    std::unique_ptr<KernelCommManager> kernelCommManager_;
    
    OperationMode currentMode_;
    bool initialized_;

    // Helper methods
    bool InstallKernelDriver();
    bool UninstallKernelDriver();
    bool EnableTestSigning();
    bool ValidateKernelModeRequirements();
};

