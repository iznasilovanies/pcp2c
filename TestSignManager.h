#pragma once

#include <string>
#include <windows.h>

class TestSignManager {
public:
    TestSignManager();
    ~TestSignManager();

    // Test signing management
    static bool IsTestSigningEnabled();
    static bool EnableTestSigning();
    static bool DisableTestSigning();
    static bool RequiresReboot();

    // Driver management
    bool InstallDriver(const std::string& driverFileName);
    bool UninstallDriver();
    bool IsDriverLoaded();
    bool StartDriver();
    bool StopDriver();

    // Driver file operations
    bool CopyDriverToSystem(const std::string& sourcePath);
    bool CreateDriverService(const std::string& driverPath);
    bool DeleteDriverService();

    // Status
    std::string GetDriverStatus();
    std::string GetTestSigningStatus();

private:
    static const std::string DRIVER_NAME;
    static const std::string DRIVER_DISPLAY_NAME;
    static const std::string DRIVER_SERVICE_NAME;
    static const std::string DRIVER_SYSTEM_PATH;

    // Helper methods
    static bool ExecuteBCDCommand(const std::string& command);
    static bool ExecuteElevatedCommand(const std::string& command);
    static std::string ExecuteCommandAndGetOutput(const std::string& command);
    
    bool IsServiceInstalled(const std::string& serviceName);
    bool IsServiceRunning(const std::string& serviceName);
    
    SC_HANDLE OpenServiceManager();
    SC_HANDLE OpenDriverService(SC_HANDLE hSCManager);
};

