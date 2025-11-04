#pragma once

#include <ntddk.h>

// Driver names and paths
#define DRIVER_NAME L"\\Device\\SecretTweakDriver"
#define SYMLINK_NAME L"\\DosDevices\\SecretTweak"
#define DRIVER_TAG 'TWKS' // 'SKWT' reversed for pool tag

// IOCTL definitions
#define IOCTL_PROTECT_THREADS    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_OPTIMIZE_IRQ       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_ISOLATE_CORES      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_GET_STATUS         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Structures shared with user-mode
typedef struct _THREAD_PROTECTION_REQUEST {
    ULONG ThreadId;
    ULONG ProtectionLevel;
} THREAD_PROTECTION_REQUEST, *PTHREAD_PROTECTION_REQUEST;

typedef struct _IRQ_OPTIMIZATION_REQUEST {
    ULONG IrqNumber;
    ULONG_PTR AffinityMask;
} IRQ_OPTIMIZATION_REQUEST, *PIRQ_OPTIMIZATION_REQUEST;

typedef struct _CORE_ISOLATION_REQUEST {
    ULONG_PTR OccupiedCores;
    ULONG_PTR WeakCores;
    ULONG_PTR GameCores;
} CORE_ISOLATION_REQUEST, *PCORE_ISOLATION_REQUEST;

typedef struct _DRIVER_STATUS_RESPONSE {
    BOOLEAN IsOperational;
    ULONG Version;
    ULONG LastError;
} DRIVER_STATUS_RESPONSE, *PDRIVER_STATUS_RESPONSE;

// Driver global data
typedef struct _DRIVER_CONTEXT {
    PDEVICE_OBJECT DeviceObject;
    UNICODE_STRING DeviceName;
    UNICODE_STRING SymbolicLink;
    BOOLEAN IsOperational;
    ULONG LastError;
} DRIVER_CONTEXT, *PDRIVER_CONTEXT;

// Dispatch routines
DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD DriverUnload;

_Dispatch_type_(IRP_MJ_CREATE)
_Dispatch_type_(IRP_MJ_CLOSE)
DRIVER_DISPATCH DriverCreateClose;

_Dispatch_type_(IRP_MJ_DEVICE_CONTROL)
DRIVER_DISPATCH DriverDeviceControl;

// IOCTL handlers
NTSTATUS HandleProtectThreads(PIRP Irp);
NTSTATUS HandleOptimizeIRQ(PIRP Irp);
NTSTATUS HandleIsolateCores(PIRP Irp);
NTSTATUS HandleGetStatus(PIRP Irp);

// Global driver context
extern DRIVER_CONTEXT g_DriverContext;

