#pragma once

#include <windows.h>
#include <string>
#include <vector>

// IOCTL definitions (shared with kernel driver)
#define IOCTL_PROTECT_THREADS    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_OPTIMIZE_IRQ       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_ISOLATE_CORES      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_GET_STATUS         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Shared structures
typedef struct _THREAD_PROTECTION_REQUEST {
    ULONG ThreadId;
    ULONG ProtectionLevel;
} THREAD_PROTECTION_REQUEST;

typedef struct _IRQ_OPTIMIZATION_REQUEST {
    ULONG IrqNumber;
    ULONG_PTR AffinityMask;
} IRQ_OPTIMIZATION_REQUEST;

typedef struct _CORE_ISOLATION_REQUEST {
    ULONG_PTR OccupiedCores;
    ULONG_PTR WeakCores;
    ULONG_PTR GameCores;
} CORE_ISOLATION_REQUEST;

typedef struct _DRIVER_STATUS_RESPONSE {
    BOOLEAN IsOperational;
    ULONG Version;
    ULONG LastError;
} DRIVER_STATUS_RESPONSE;

class KernelCommManager {
public:
    KernelCommManager();
    ~KernelCommManager();

    // Initialization
    bool Initialize();
    void Shutdown();

    // Connection management
    bool ConnectToDriver();
    bool IsConnected() const { return isConnected_; }

    // Kernel operations (via IOCTL)
    bool ProtectSystemThreads(const std::vector<DWORD>& threadIds, ULONG protectionLevel);
    bool OptimizeIRQAffinity(ULONG irqNumber, ULONG_PTR affinityMask);
    bool IsolateCPUCores(const std::vector<int>& occupiedCores, 
                         const std::vector<int>& weakCores,
                         const std::vector<int>& gameCores);
    
    // Status
    bool GetDriverStatus(DRIVER_STATUS_RESPONSE& status);
    std::string GetLastError() const { return lastError_; }

private:
    HANDLE hDriver_;
    bool isConnected_;
    std::string lastError_;

    static const std::string DRIVER_DEVICE_NAME;

    // IOCTL helper
    bool SendIoctl(DWORD ioctlCode, PVOID inputBuffer, DWORD inputSize, 
                   PVOID outputBuffer, DWORD outputSize);

    // Error handling
    void SetLastError(const std::string& error);
    void LogError(const std::string& message);
    void LogInfo(const std::string& message);
};

