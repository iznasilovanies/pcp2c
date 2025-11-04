#include "KernelCommManager.h"
#include <iostream>

const std::string KernelCommManager::DRIVER_DEVICE_NAME = "\\\\.\\SecretTweak";

KernelCommManager::KernelCommManager()
    : hDriver_(INVALID_HANDLE_VALUE)
    , isConnected_(false)
{
}

KernelCommManager::~KernelCommManager() {
    Shutdown();
}

bool KernelCommManager::Initialize() {
    LogInfo("Initializing kernel communication...");

    if (isConnected_) {
        LogInfo("Already connected to driver");
        return true;
    }

    return ConnectToDriver();
}

void KernelCommManager::Shutdown() {
    if (hDriver_ != INVALID_HANDLE_VALUE) {
        LogInfo("Closing driver handle...");
        CloseHandle(hDriver_);
        hDriver_ = INVALID_HANDLE_VALUE;
        isConnected_ = false;
    }
}

bool KernelCommManager::ConnectToDriver() {
    LogInfo("Connecting to kernel driver...");

    hDriver_ = CreateFileA(
        DRIVER_DEVICE_NAME.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (hDriver_ == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        SetLastError("Failed to open driver device, error code: " + std::to_string(error));
        LogError(lastError_);
        return false;
    }

    isConnected_ = true;
    LogInfo("Connected to kernel driver successfully");
    return true;
}

bool KernelCommManager::ProtectSystemThreads(const std::vector<DWORD>& threadIds, ULONG protectionLevel) {
    if (!isConnected_) {
        SetLastError("Not connected to driver");
        return false;
    }

    LogInfo("Protecting system threads (count: " + std::to_string(threadIds.size()) + ")");

    bool allSuccess = true;
    for (DWORD threadId : threadIds) {
        THREAD_PROTECTION_REQUEST request;
        request.ThreadId = threadId;
        request.ProtectionLevel = protectionLevel;

        if (!SendIoctl(IOCTL_PROTECT_THREADS, &request, sizeof(request), nullptr, 0)) {
            LogError("Failed to protect thread " + std::to_string(threadId));
            allSuccess = false;
        }
    }

    return allSuccess;
}

bool KernelCommManager::OptimizeIRQAffinity(ULONG irqNumber, ULONG_PTR affinityMask) {
    if (!isConnected_) {
        SetLastError("Not connected to driver");
        return false;
    }

    LogInfo("Optimizing IRQ affinity for IRQ " + std::to_string(irqNumber));

    IRQ_OPTIMIZATION_REQUEST request;
    request.IrqNumber = irqNumber;
    request.AffinityMask = affinityMask;

    if (!SendIoctl(IOCTL_OPTIMIZE_IRQ, &request, sizeof(request), nullptr, 0)) {
        LogError("Failed to optimize IRQ affinity");
        return false;
    }

    LogInfo("IRQ affinity optimized successfully");
    return true;
}

bool KernelCommManager::IsolateCPUCores(const std::vector<int>& occupiedCores,
                                        const std::vector<int>& weakCores,
                                        const std::vector<int>& gameCores) {
    if (!isConnected_) {
        SetLastError("Not connected to driver");
        return false;
    }

    LogInfo("Isolating CPU cores...");

    // Convert core lists to bitmasks
    ULONG_PTR occupiedMask = 0;
    for (int core : occupiedCores) {
        occupiedMask |= (1ULL << core);
    }

    ULONG_PTR weakMask = 0;
    for (int core : weakCores) {
        weakMask |= (1ULL << core);
    }

    ULONG_PTR gameMask = 0;
    for (int core : gameCores) {
        gameMask |= (1ULL << core);
    }

    CORE_ISOLATION_REQUEST request;
    request.OccupiedCores = occupiedMask;
    request.WeakCores = weakMask;
    request.GameCores = gameMask;

    if (!SendIoctl(IOCTL_ISOLATE_CORES, &request, sizeof(request), nullptr, 0)) {
        LogError("Failed to isolate CPU cores");
        return false;
    }

    LogInfo("CPU cores isolated successfully");
    return true;
}

bool KernelCommManager::GetDriverStatus(DRIVER_STATUS_RESPONSE& status) {
    if (!isConnected_) {
        SetLastError("Not connected to driver");
        return false;
    }

    if (!SendIoctl(IOCTL_GET_STATUS, nullptr, 0, &status, sizeof(status))) {
        LogError("Failed to get driver status");
        return false;
    }

    return true;
}

bool KernelCommManager::SendIoctl(DWORD ioctlCode, PVOID inputBuffer, DWORD inputSize,
                                  PVOID outputBuffer, DWORD outputSize) {
    if (hDriver_ == INVALID_HANDLE_VALUE) {
        SetLastError("Invalid driver handle");
        return false;
    }

    DWORD bytesReturned = 0;
    BOOL result = DeviceIoControl(
        hDriver_,
        ioctlCode,
        inputBuffer,
        inputSize,
        outputBuffer,
        outputSize,
        &bytesReturned,
        nullptr
    );

    if (!result) {
        DWORD error = GetLastError();
        SetLastError("DeviceIoControl failed, error code: " + std::to_string(error));
        return false;
    }

    return true;
}

void KernelCommManager::SetLastError(const std::string& error) {
    lastError_ = error;
}

void KernelCommManager::LogError(const std::string& message) {
    std::cerr << "[KernelCommManager] ERROR: " << message << std::endl;
}

void KernelCommManager::LogInfo(const std::string& message) {
    std::cout << "[KernelCommManager] " << message << std::endl;
}

