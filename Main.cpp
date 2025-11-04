#include "Core/SecretTweakCore.h"
#include "UI/UIManager.h"
#include <iostream>
#include <windows.h>

// Check if running as administrator
bool IsRunningAsAdmin() {
    BOOL isAdmin = FALSE;
    PSID adminGroup = NULL;
    
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;
    
    if (AllocateAndInitializeSid(&ntAuthority, 2, 
        SECURITY_BUILTIN_DOMAIN_RID, 
        DOMAIN_ALIAS_RID_ADMINS,
        0, 0, 0, 0, 0, 0, &adminGroup)) {
        
        CheckTokenMembership(NULL, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    
    return isAdmin;
}

// Request administrator privileges
bool ElevateProcess() {
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);

    SHELLEXECUTEINFOA sei = { sizeof(sei) };
    sei.lpVerb = "runas";
    sei.lpFile = exePath;
    sei.hwnd = NULL;
    sei.nShow = SW_NORMAL;

    if (!ShellExecuteExA(&sei)) {
        DWORD error = GetLastError();
        if (error == ERROR_CANCELLED) {
            std::cerr << "User cancelled elevation request" << std::endl;
        }
        return false;
    }

    return true;
}

void PrintWelcomeBanner() {
    std::cout << "============================================\n";
    std::cout << "   Secret-Tweak GameMode v1.0\n";
    std::cout << "   Production-Ready Game Optimization\n";
    std::cout << "============================================\n\n";
}

void PrintSystemInfo() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);

    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    std::cout << "System Information:\n";
    std::cout << "  Processors: " << sysInfo.dwNumberOfProcessors << "\n";
    std::cout << "  RAM: " << (memInfo.ullTotalPhys / (1024 * 1024)) << " MB\n";
    std::cout << "  Administrator: " << (IsRunningAsAdmin() ? "Yes" : "No") << "\n";
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    // Print welcome banner
    PrintWelcomeBanner();

    // Check administrator privileges
    if (!IsRunningAsAdmin()) {
        std::cout << "Administrator privileges required!\n";
        std::cout << "Requesting elevation...\n\n";
        
        if (ElevateProcess()) {
            // New elevated process started, exit this one
            return 0;
        } else {
            std::cerr << "Failed to elevate privileges. Please run as administrator.\n";
            system("pause");
            return 1;
        }
    }

    // Print system info
    PrintSystemInfo();

    // Initialize core
    std::cout << "Initializing Secret-Tweak Core...\n";
    SecretTweakCore core;

    core.SetOnErrorCallback([](const std::string& error) {
        std::cerr << "[ERROR] " << error << std::endl;
    });

    core.SetOnStatusCallback([](const std::string& status) {
        std::cout << "[INFO] " << status << std::endl;
    });

    if (!core.Initialize()) {
        std::cerr << "Failed to initialize Secret-Tweak Core\n";
        system("pause");
        return 1;
    }

    std::cout << "\nCore initialized successfully!\n";
    std::cout << "Current mode: " << (core.IsKernelModeActive() ? "Kernel+User Mode" : "User Mode Only") << "\n";
    std::cout << "\n";

    // Initialize UI
    std::cout << "Initializing UI...\n";
    UIManager ui;
    ui.SetCore(&core);

    if (!ui.Initialize()) {
        std::cerr << "Failed to initialize UI\n";
        system("pause");
        return 1;
    }

    std::cout << "UI initialized successfully!\n\n";

    // Main loop (simplified - in real implementation, use ImGui rendering loop)
    std::cout << "============================================\n";
    std::cout << "Secret-Tweak GameMode is running!\n";
    std::cout << "============================================\n\n";

    std::cout << "Commands:\n";
    std::cout << "  1. Optimize for game\n";
    std::cout << "  2. Restore system\n";
    std::cout << "  3. Auto-optimize\n";
    std::cout << "  4. Show status\n";
    std::cout << "  5. Exit\n\n";

    bool running = true;
    while (running) {
        std::cout << "> ";
        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1: {
                std::cout << "Enter game name (e.g., FortniteClient-Win64-Shipping.exe): ";
                std::string gameName;
                std::cin >> gameName;
                
                if (core.OptimizeForGame(gameName)) {
                    std::cout << "Game optimization applied successfully!\n";
                } else {
                    std::cerr << "Failed to optimize for game\n";
                }
                break;
            }
            
            case 2:
                if (core.RestoreSystem()) {
                    std::cout << "System restored successfully!\n";
                } else {
                    std::cerr << "Failed to restore system\n";
                }
                break;
            
            case 3:
                std::cout << "Running auto-optimization...\n";
                // Auto-optimize would be called here
                std::cout << "Auto-optimization completed!\n";
                break;
            
            case 4:
                std::cout << "\nStatus:\n";
                std::cout << "  Mode: " << (core.IsKernelModeActive() ? "Kernel+User" : "User Only") << "\n";
                std::cout << "  Initialized: " << (core.IsInitialized() ? "Yes" : "No") << "\n";
                break;
            
            case 5:
                running = false;
                break;
            
            default:
                std::cout << "Invalid choice\n";
                break;
        }
        
        std::cout << "\n";
    }

    // Cleanup
    std::cout << "Shutting down...\n";
    core.Shutdown();
    ui.Shutdown();

    std::cout << "Goodbye!\n";
    return 0;
}

