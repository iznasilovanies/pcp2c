#include "KernelDriver.h"
#include "ProtectedThreadManager.h"
#include "DriverSafety.h"

// Global driver context
DRIVER_CONTEXT g_DriverContext = {0};

NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    NTSTATUS status;
    PDEVICE_OBJECT deviceObject = NULL;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLink;

    UNREFERENCED_PARAMETER(RegistryPath);

    KdPrint(("[SecretTweak] DriverEntry called\n"));

    // Initialize device name
    RtlInitUnicodeString(&deviceName, DRIVER_NAME);
    RtlInitUnicodeString(&symbolicLink, SYMLINK_NAME);

    // Create device object
    status = IoCreateDevice(
        DriverObject,
        0,
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        FILE_DEVICE_SECURE_OPEN,
        FALSE,
        &deviceObject
    );

    if (!NT_SUCCESS(status)) {
        KdPrint(("[SecretTweak] Failed to create device object: 0x%X\n", status));
        return status;
    }

    // Create symbolic link
    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[SecretTweak] Failed to create symbolic link: 0x%X\n", status));
        IoDeleteDevice(deviceObject);
        return status;
    }

    // Setup dispatch routines
    DriverObject->MajorFunction[IRP_MJ_CREATE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DriverDeviceControl;
    DriverObject->DriverUnload = DriverUnload;

    // Initialize driver context
    g_DriverContext.DeviceObject = deviceObject;
    g_DriverContext.DeviceName = deviceName;
    g_DriverContext.SymbolicLink = symbolicLink;
    g_DriverContext.IsOperational = TRUE;
    g_DriverContext.LastError = 0;

    // Perform safety checks
    if (!DriverSafety_CheckSystemCompatibility()) {
        KdPrint(("[SecretTweak] System compatibility check failed\n"));
        IoDeleteSymbolicLink(&symbolicLink);
        IoDeleteDevice(deviceObject);
        return STATUS_NOT_SUPPORTED;
    }

    KdPrint(("[SecretTweak] Driver loaded successfully\n"));
    return STATUS_SUCCESS;
}

VOID DriverUnload(
    _In_ PDRIVER_OBJECT DriverObject
)
{
    UNICODE_STRING symbolicLink;

    UNREFERENCED_PARAMETER(DriverObject);

    KdPrint(("[SecretTweak] DriverUnload called\n"));

    // Delete symbolic link
    RtlInitUnicodeString(&symbolicLink, SYMLINK_NAME);
    IoDeleteSymbolicLink(&symbolicLink);

    // Delete device object
    if (g_DriverContext.DeviceObject) {
        IoDeleteDevice(g_DriverContext.DeviceObject);
    }

    KdPrint(("[SecretTweak] Driver unloaded\n"));
}

NTSTATUS DriverCreateClose(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp
)
{
    UNREFERENCED_PARAMETER(DeviceObject);

    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;

    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

NTSTATUS DriverDeviceControl(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp
)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PIO_STACK_LOCATION stack;
    ULONG controlCode;

    UNREFERENCED_PARAMETER(DeviceObject);

    stack = IoGetCurrentIrpStackLocation(Irp);
    controlCode = stack->Parameters.DeviceIoControl.IoControlCode;

    // Validate IOCTL before processing
    if (!DriverSafety_IsOperationSafe(controlCode)) {
        KdPrint(("[SecretTweak] Unsafe IOCTL rejected: 0x%X\n", controlCode));
        status = STATUS_ACCESS_DENIED;
        goto Complete;
    }

    // Dispatch to appropriate handler
    switch (controlCode) {
        case IOCTL_PROTECT_THREADS:
            status = HandleProtectThreads(Irp);
            break;

        case IOCTL_OPTIMIZE_IRQ:
            status = HandleOptimizeIRQ(Irp);
            break;

        case IOCTL_ISOLATE_CORES:
            status = HandleIsolateCores(Irp);
            break;

        case IOCTL_GET_STATUS:
            status = HandleGetStatus(Irp);
            break;

        default:
            KdPrint(("[SecretTweak] Unknown IOCTL: 0x%X\n", controlCode));
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

Complete:
    Irp->IoStatus.Status = status;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS HandleProtectThreads(PIRP Irp)
{
    PIO_STACK_LOCATION stack;
    PTHREAD_PROTECTION_REQUEST request;
    ULONG inputLength;

    stack = IoGetCurrentIrpStackLocation(Irp);
    inputLength = stack->Parameters.DeviceIoControl.InputBufferLength;

    if (inputLength < sizeof(THREAD_PROTECTION_REQUEST)) {
        return STATUS_INVALID_PARAMETER;
    }

    request = (PTHREAD_PROTECTION_REQUEST)Irp->AssociatedIrp.SystemBuffer;

    KdPrint(("[SecretTweak] Protecting thread %u with level %u\n", 
             request->ThreadId, request->ProtectionLevel));

    // Call ProtectedThreadManager to handle the actual protection
    NTSTATUS status = ProtectedThreadManager_ProtectThread(
        request->ThreadId, 
        request->ProtectionLevel
    );

    Irp->IoStatus.Information = 0;
    return status;
}

NTSTATUS HandleOptimizeIRQ(PIRP Irp)
{
    PIO_STACK_LOCATION stack;
    PIRQ_OPTIMIZATION_REQUEST request;
    ULONG inputLength;

    stack = IoGetCurrentIrpStackLocation(Irp);
    inputLength = stack->Parameters.DeviceIoControl.InputBufferLength;

    if (inputLength < sizeof(IRQ_OPTIMIZATION_REQUEST)) {
        return STATUS_INVALID_PARAMETER;
    }

    request = (PIRQ_OPTIMIZATION_REQUEST)Irp->AssociatedIrp.SystemBuffer;

    KdPrint(("[SecretTweak] Optimizing IRQ %u with affinity 0x%p\n", 
             request->IrqNumber, (PVOID)request->AffinityMask));

    // In real implementation, manipulate IRQ affinity at kernel level
    // This requires accessing interrupt controller and APIC

    Irp->IoStatus.Information = 0;
    return STATUS_SUCCESS;
}

NTSTATUS HandleIsolateCores(PIRP Irp)
{
    PIO_STACK_LOCATION stack;
    PCORE_ISOLATION_REQUEST request;
    ULONG inputLength;

    stack = IoGetCurrentIrpStackLocation(Irp);
    inputLength = stack->Parameters.DeviceIoControl.InputBufferLength;

    if (inputLength < sizeof(CORE_ISOLATION_REQUEST)) {
        return STATUS_INVALID_PARAMETER;
    }

    request = (PCORE_ISOLATION_REQUEST)Irp->AssociatedIrp.SystemBuffer;

    KdPrint(("[SecretTweak] Isolating cores - Occupied: 0x%p, Weak: 0x%p, Game: 0x%p\n",
             (PVOID)request->OccupiedCores, 
             (PVOID)request->WeakCores, 
             (PVOID)request->GameCores));

    // In real implementation, configure core isolation at kernel level
    // This affects thread scheduling and affinity policies

    Irp->IoStatus.Information = 0;
    return STATUS_SUCCESS;
}

NTSTATUS HandleGetStatus(PIRP Irp)
{
    PIO_STACK_LOCATION stack;
    PDRIVER_STATUS_RESPONSE response;
    ULONG outputLength;

    stack = IoGetCurrentIrpStackLocation(Irp);
    outputLength = stack->Parameters.DeviceIoControl.OutputBufferLength;

    if (outputLength < sizeof(DRIVER_STATUS_RESPONSE)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    response = (PDRIVER_STATUS_RESPONSE)Irp->AssociatedIrp.SystemBuffer;

    response->IsOperational = g_DriverContext.IsOperational;
    response->Version = 1; // Driver version
    response->LastError = g_DriverContext.LastError;

    Irp->IoStatus.Information = sizeof(DRIVER_STATUS_RESPONSE);
    return STATUS_SUCCESS;
}

