#pragma once

// Common types and constants shared between User-Mode and Kernel-Mode

// Operation modes
enum OperationMode {
    MODE_USER_ONLY = 0,
    MODE_USER_AND_KERNEL = 1
};

// Priority levels
enum ThreadPriority {
    PRIORITY_IDLE = -15,
    PRIORITY_LOWEST = -2,
    PRIORITY_BELOW_NORMAL = -1,
    PRIORITY_NORMAL = 0,
    PRIORITY_ABOVE_NORMAL = 1,
    PRIORITY_HIGHEST = 2,
    PRIORITY_TIME_CRITICAL = 15
};

// Protection levels
enum ProtectionLevel {
    PROTECTION_NONE = 0,
    PROTECTION_LOW = 1,
    PROTECTION_MEDIUM = 2,
    PROTECTION_HIGH = 3,
    PROTECTION_CRITICAL = 4
};

// CPU Architecture types
enum CPUArchitectureType {
    CPU_ARCH_UNKNOWN = 0,
    CPU_ARCH_INTEL_HYBRID = 1,
    CPU_ARCH_AMD_CCD = 2,
    CPU_ARCH_HOMOGENEOUS = 3
};

// Affinity presets (as bitmasks)
#define AFFINITY_ECORES     0xFF00ULL  // E-cores only (example)
#define AFFINITY_CCD1       0x000FULL  // First CCD
#define AFFINITY_CCD2       0x00F0ULL  // Second CCD
#define AFFINITY_ALL        0xFFFFULL  // All cores

// Error codes
#define ERROR_SUCCESS_CODE           0
#define ERROR_NOT_INITIALIZED        1
#define ERROR_INVALID_PARAMETER      2
#define ERROR_OPERATION_FAILED       3
#define ERROR_KERNEL_MODE_REQUIRED   4
#define ERROR_DRIVER_NOT_LOADED      5
#define ERROR_TEST_SIGNING_REQUIRED  6

// Configuration constants
#define MAX_GAME_NAME_LENGTH    256
#define MAX_PROCESS_NAME_LENGTH 64
#define MAX_THREAD_NAME_LENGTH  64
#define MAX_PATH_LENGTH         260

// Version information
#define APP_VERSION_MAJOR 1
#define APP_VERSION_MINOR 0
#define APP_VERSION_BUILD 0
#define APP_VERSION_STRING "1.0.0"

// Default core configurations
#define DEFAULT_OCCUPIED_CORES_INTEL    {6, 10, 14}
#define DEFAULT_OCCUPIED_CORES_AMD      {8, 9, 10, 11}
#define DEFAULT_WEAK_CORES              {8, 2, 4}

