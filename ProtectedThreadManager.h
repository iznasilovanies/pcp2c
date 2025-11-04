#pragma once

#include <ntddk.h>

// Protected thread management functions

NTSTATUS ProtectedThreadManager_ProtectThread(
    _In_ ULONG ThreadId,
    _In_ ULONG ProtectionLevel
);

NTSTATUS ProtectedThreadManager_SetThreadAffinity(
    _In_ ULONG ThreadId,
    _In_ ULONG_PTR AffinityMask
);

NTSTATUS ProtectedThreadManager_SetThreadPriority(
    _In_ ULONG ThreadId,
    _In_ LONG Priority
);

// Helper functions
NTSTATUS GetThreadById(
    _In_ ULONG ThreadId,
    _Out_ PETHREAD* Thread
);

BOOLEAN IsThreadProtected(
    _In_ PETHREAD Thread
);

// Protected thread list (System, CSRSS, etc.)
static const WCHAR* PROTECTED_THREAD_NAMES[] = {
    L"System",
    L"csrss.exe",
    L"winlogon.exe"
};

