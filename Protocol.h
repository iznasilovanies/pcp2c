#pragma once

// Shared protocol definitions between User-Mode and Kernel-Mode

#ifndef CTL_CODE
    #define CTL_CODE(DeviceType, Function, Method, Access) \
        (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))
#endif

#ifndef FILE_DEVICE_UNKNOWN
    #define FILE_DEVICE_UNKNOWN 0x00000022
#endif

#ifndef METHOD_BUFFERED
    #define METHOD_BUFFERED 0
#endif

#ifndef FILE_ANY_ACCESS
    #define FILE_ANY_ACCESS 0
#endif

// IOCTL definitions
#define IOCTL_PROTECT_THREADS    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_OPTIMIZE_IRQ       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_ISOLATE_CORES      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_GET_STATUS         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Shared structures
#ifdef __cplusplus
extern "C" {
#endif

typedef struct _THREAD_PROTECTION_REQUEST {
    unsigned long ThreadId;
    unsigned long ProtectionLevel;
} THREAD_PROTECTION_REQUEST, *PTHREAD_PROTECTION_REQUEST;

typedef struct _IRQ_OPTIMIZATION_REQUEST {
    unsigned long IrqNumber;
    unsigned long long AffinityMask;
} IRQ_OPTIMIZATION_REQUEST, *PIRQ_OPTIMIZATION_REQUEST;

typedef struct _CORE_ISOLATION_REQUEST {
    unsigned long long OccupiedCores;
    unsigned long long WeakCores;
    unsigned long long GameCores;
} CORE_ISOLATION_REQUEST, *PCORE_ISOLATION_REQUEST;

typedef struct _DRIVER_STATUS_RESPONSE {
    unsigned char IsOperational;
    unsigned long Version;
    unsigned long LastError;
} DRIVER_STATUS_RESPONSE, *PDRIVER_STATUS_RESPONSE;

#ifdef __cplusplus
}
#endif

// Driver device name (user-mode access)
#define DRIVER_DEVICE_NAME "\\\\.\\SecretTweak"
#define DRIVER_DEVICE_NAME_W L"\\\\.\\SecretTweak"

// Driver version
#define DRIVER_VERSION_MAJOR 1
#define DRIVER_VERSION_MINOR 0
#define DRIVER_VERSION_BUILD 0

