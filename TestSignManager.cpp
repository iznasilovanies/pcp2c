#include "TestSignManager.h"
#include <iostream>
#include <sstream>
#include <filesystem>
#include <array>

const std::string TestSignManager::DRIVER_NAME = "SecretTweak";
const std::string TestSignManager::DRIVER_DISPLAY_NAME = "Secret-Tweak GameMode Driver";
const std::string TestSignManager::DRIVER_SERVICE_NAME = "SecretTweak";
const std::string TestSignManager::DRIVER_SYSTEM_PATH = "C:\\Windows\\System32\\drivers\\SecretTweak-KM.sys";

TestSignManager::TestSignManager() = default;
TestSignManager::~TestSignManager() = default;

bool TestSignManager::IsTestSigningEnabled() {
    std::string output = ExecuteCommandAndGetOutput("bcdedit /enum {current}");
    
    // Check if test signing is on
    return (output.find("testsigning") != std::string::npos && 
            output.find("Yes") != std::string::npos);
}

bool TestSignManager::EnableTestSigning() {
    std::cout << "[TestSignManager] Enabling test signing..." << std::endl;

    if (IsTestSigningEnabled()) {
        std::cout << "[TestSignManager] Test signing already enabled" << std::endl;
        return true;
    }

    if (!ExecuteBCDCommand("bcdedit /set testsigning on")) {
        std::cerr << "[TestSignManager] Failed to enable test signing" << std::endl;
        return false;
    }

    std::cout << "[TestSignManager] Test signing enabled - REBOOT REQUIRED" << std::endl;
    return true;
}

bool TestSignManager::DisableTestSigning() {
    std::cout << "[TestSignManager] Disabling test signing..." << std::endl;

    if (!IsTestSigningEnabled()) {
        std::cout << "[TestSignManager] Test signing already disabled" << std::endl;
        return true;
    }

    if (!ExecuteBCDCommand("bcdedit /set testsigning off")) {
        std::cerr << "[TestSignManager] Failed to disable test signing" << std::endl;
        return false;
    }

    std::cout << "[TestSignManager] Test signing disabled - REBOOT REQUIRED" << std::endl;
    return true;
}

bool TestSignManager::RequiresReboot() {
    // Check if test signing change requires reboot
    // This is always true after changing test signing
    return true;
}

bool TestSignManager::InstallDriver(const std::string& driverFileName) {
    std::cout << "[TestSignManager] Installing driver: " << driverFileName << std::endl;

    // Step 1: Check test signing
    if (!IsTestSigningEnabled()) {
        std::cerr << "[TestSignManager] Test signing must be enabled first" << std::endl;
        return false;
    }

    // Step 2: Copy driver to system32/drivers
    std::string sourcePath = driverFileName;
    if (!std::filesystem::exists(sourcePath)) {
        // Try current directory
        sourcePath = "./" + driverFileName;
    }

    if (!CopyDriverToSystem(sourcePath)) {
        std::cerr << "[TestSignManager] Failed to copy driver to system" << std::endl;
        return false;
    }

    // Step 3: Create service
    if (!CreateDriverService(DRIVER_SYSTEM_PATH)) {
        std::cerr << "[TestSignManager] Failed to create driver service" << std::endl;
        return false;
    }

    // Step 4: Start driver
    if (!StartDriver()) {
        std::cerr << "[TestSignManager] Failed to start driver" << std::endl;
        return false;
    }

    std::cout << "[TestSignManager] Driver installed and started successfully" << std::endl;
    return true;
}

bool TestSignManager::UninstallDriver() {
    std::cout << "[TestSignManager] Uninstalling driver..." << std::endl;

    // Step 1: Stop driver
    StopDriver();

    // Step 2: Delete service
    if (!DeleteDriverService()) {
        std::cerr << "[TestSignManager] Failed to delete driver service" << std::endl;
        return false;
    }

    // Step 3: Delete driver file (optional - keep for reinstall)
    // std::filesystem::remove(DRIVER_SYSTEM_PATH);

    std::cout << "[TestSignManager] Driver uninstalled successfully" << std::endl;
    return true;
}

bool TestSignManager::IsDriverLoaded() {
    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        return false;
    }

    bool loaded = IsServiceRunning(DRIVER_SERVICE_NAME);
    CloseServiceHandle(hSCManager);
    
    return loaded;
}

bool TestSignManager::StartDriver() {
    std::cout << "[TestSignManager] Starting driver..." << std::endl;

    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        std::cerr << "[TestSignManager] Failed to open service manager" << std::endl;
        return false;
    }

    SC_HANDLE hService = OpenDriverService(hSCManager);
    if (!hService) {
        std::cerr << "[TestSignManager] Failed to open driver service" << std::endl;
        CloseServiceHandle(hSCManager);
        return false;
    }

    bool result = StartService(hService, 0, nullptr);
    if (!result) {
        DWORD error = GetLastError();
        if (error != ERROR_SERVICE_ALREADY_RUNNING) {
            std::cerr << "[TestSignManager] Failed to start service, error: " << error << std::endl;
            CloseServiceHandle(hService);
            CloseServiceHandle(hSCManager);
            return false;
        }
        // Service already running - this is OK
        std::cout << "[TestSignManager] Driver already running" << std::endl;
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    std::cout << "[TestSignManager] Driver started successfully" << std::endl;
    return true;
}

bool TestSignManager::StopDriver() {
    std::cout << "[TestSignManager] Stopping driver..." << std::endl;

    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenDriverService(hSCManager);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS status;
    bool result = ControlService(hService, SERVICE_CONTROL_STOP, &status);
    
    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    if (result) {
        std::cout << "[TestSignManager] Driver stopped successfully" << std::endl;
    }

    return result;
}

bool TestSignManager::CopyDriverToSystem(const std::string& sourcePath) {
    std::cout << "[TestSignManager] Copying driver to system..." << std::endl;

    if (!std::filesystem::exists(sourcePath)) {
        std::cerr << "[TestSignManager] Source driver file not found: " << sourcePath << std::endl;
        return false;
    }

    try {
        std::filesystem::copy_file(
            sourcePath, 
            DRIVER_SYSTEM_PATH, 
            std::filesystem::copy_options::overwrite_existing
        );
        std::cout << "[TestSignManager] Driver copied successfully" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[TestSignManager] Failed to copy driver: " << e.what() << std::endl;
        return false;
    }
}

bool TestSignManager::CreateDriverService(const std::string& driverPath) {
    std::cout << "[TestSignManager] Creating driver service..." << std::endl;

    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        std::cerr << "[TestSignManager] Failed to open service manager" << std::endl;
        return false;
    }

    // Check if service already exists
    if (IsServiceInstalled(DRIVER_SERVICE_NAME)) {
        std::cout << "[TestSignManager] Service already exists" << std::endl;
        CloseServiceHandle(hSCManager);
        return true;
    }

    SC_HANDLE hService = CreateServiceA(
        hSCManager,
        DRIVER_SERVICE_NAME.c_str(),
        DRIVER_DISPLAY_NAME.c_str(),
        SERVICE_ALL_ACCESS,
        SERVICE_KERNEL_DRIVER,
        SERVICE_DEMAND_START,
        SERVICE_ERROR_NORMAL,
        driverPath.c_str(),
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr
    );

    if (!hService) {
        DWORD error = GetLastError();
        std::cerr << "[TestSignManager] Failed to create service, error: " << error << std::endl;
        CloseServiceHandle(hSCManager);
        return false;
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    std::cout << "[TestSignManager] Driver service created successfully" << std::endl;
    return true;
}

bool TestSignManager::DeleteDriverService() {
    std::cout << "[TestSignManager] Deleting driver service..." << std::endl;

    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenDriverService(hSCManager);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    bool result = DeleteService(hService);
    
    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    if (result) {
        std::cout << "[TestSignManager] Service deleted successfully" << std::endl;
    }

    return result;
}

std::string TestSignManager::GetDriverStatus() {
    if (!IsTestSigningEnabled()) {
        return "Test signing disabled";
    }

    if (!IsDriverLoaded()) {
        return "Driver not loaded";
    }

    return "Driver operational";
}

std::string TestSignManager::GetTestSigningStatus() {
    return IsTestSigningEnabled() ? "Enabled" : "Disabled";
}

bool TestSignManager::ExecuteBCDCommand(const std::string& command) {
    return ExecuteElevatedCommand(command);
}

bool TestSignManager::ExecuteElevatedCommand(const std::string& command) {
    std::cout << "[TestSignManager] Executing: " << command << std::endl;

    SHELLEXECUTEINFOA sei = { sizeof(sei) };
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = "runas"; // Run as administrator
    sei.lpFile = "cmd.exe";
    std::string params = "/c " + command;
    sei.lpParameters = params.c_str();
    sei.nShow = SW_HIDE;

    if (!ShellExecuteExA(&sei)) {
        DWORD error = GetLastError();
        std::cerr << "[TestSignManager] Failed to execute command, error: " << error << std::endl;
        return false;
    }

    // Wait for command to complete
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, INFINITE);
        
        DWORD exitCode;
        GetExitCodeProcess(sei.hProcess, &exitCode);
        CloseHandle(sei.hProcess);

        return (exitCode == 0);
    }

    return true;
}

std::string TestSignManager::ExecuteCommandAndGetOutput(const std::string& command) {
    std::array<char, 128> buffer;
    std::string result;

    std::string fullCommand = command + " 2>&1";
    
    FILE* pipe = _popen(fullCommand.c_str(), "r");
    if (!pipe) {
        return "";
    }

    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }

    _pclose(pipe);
    return result;
}

bool TestSignManager::IsServiceInstalled(const std::string& serviceName) {
    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenServiceA(hSCManager, serviceName.c_str(), SERVICE_QUERY_STATUS);
    bool installed = (hService != nullptr);

    if (hService) {
        CloseServiceHandle(hService);
    }
    CloseServiceHandle(hSCManager);

    return installed;
}

bool TestSignManager::IsServiceRunning(const std::string& serviceName) {
    SC_HANDLE hSCManager = OpenServiceManager();
    if (!hSCManager) {
        return false;
    }

    SC_HANDLE hService = OpenServiceA(hSCManager, serviceName.c_str(), SERVICE_QUERY_STATUS);
    if (!hService) {
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS status;
    bool result = QueryServiceStatus(hService, &status);
    
    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return result && (status.dwCurrentState == SERVICE_RUNNING);
}

SC_HANDLE TestSignManager::OpenServiceManager() {
    return OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
}

SC_HANDLE TestSignManager::OpenDriverService(SC_HANDLE hSCManager) {
    return OpenServiceA(hSCManager, DRIVER_SERVICE_NAME.c_str(), SERVICE_ALL_ACCESS);
}

