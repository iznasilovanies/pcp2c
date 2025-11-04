#pragma once

#include <string>
#include <memory>
#include <functional>

// Forward declarations
class SecretTweakCore;
struct ImGuiContext;

enum class UITab {
    Games,
    System,
    AutoOptimize,
    MSIAfterburner,
    ProcessManagement
};

class UIManager {
public:
    UIManager();
    ~UIManager();

    // Initialization
    bool Initialize();
    void Shutdown();

    // Main rendering
    void RenderMainWindow();
    void Render();

    // Tabs
    void RenderGamesTab();
    void RenderSystemTab();
    void RenderAutoOptimizeTab();
    void RenderMSIAfterburnerTab();
    void RenderProcessManagementTab();

    // Dialogs
    bool ShowModeSelectionDialog();
    bool ShowTestSigningDialog();
    bool ShowKernelModeBenefits();
    
    // Status indicators
    void RenderStatusIndicators();
    void ShowKernelStatus(bool kernelMode, bool driverLoaded, bool testSigning);

    // Core reference
    void SetCore(SecretTweakCore* core) { core_ = core; }

    // Callbacks
    void SetOnOptimizeCallback(std::function<void(const std::string&)> callback) {
        onOptimizeCallback_ = callback;
    }

private:
    SecretTweakCore* core_;
    ImGuiContext* imguiContext_;
    
    UITab currentTab_;
    bool showTestSigningDialog_;
    bool showModeSelectionDialog_;
    bool showKernelBenefits_;
    
    // UI state
    char gameNameBuffer_[256];
    bool kernelModeEnabled_;
    bool driverLoaded_;
    bool testSigningEnabled_;
    
    // Callbacks
    std::function<void(const std::string&)> onOptimizeCallback_;

    // UI helpers
    void ApplyDarkTheme();
    void ApplyCustomStyling();
    void RenderHeader();
    void RenderFooter();
    
    // Colors
    void SetupColors();
    
    // ImGui window flags
    int GetMainWindowFlags();
};

