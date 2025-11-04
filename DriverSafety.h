#pragma once

#include <ntddk.h>

// Driver safety and validation functions

BOOLEAN DriverSafety_ValidateDriverSignature();
BOOLEAN DriverSafety_VerifyDriverIntegrity();
BOOLEAN DriverSafety_CheckSystemCompatibility();
BOOLEAN DriverSafety_IsOperationSafe(ULONG IoctlCode);

// Auto-rollback functions
NTSTATUS DriverSafety_CreateDriverBackup();
NTSTATUS DriverSafety_RestoreSystemState();
NTSTATUS DriverSafety_EmergencyDriverUnload();

// Backup functions
NTSTATUS DriverSafety_BackupRegistrySettings();
NTSTATUS DriverSafety_BackupSystemFiles();

// Safe IOCTL codes
static const ULONG SAFE_IOCTLS[] = {
    0x800, // IOCTL_PROTECT_THREADS
    0x801, // IOCTL_OPTIMIZE_IRQ
    0x802, // IOCTL_ISOLATE_CORES
    0x803  // IOCTL_GET_STATUS
};

#define SAFE_IOCTL_COUNT (sizeof(SAFE_IOCTLS) / sizeof(ULONG))

