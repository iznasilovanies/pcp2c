#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>

struct SystemSnapshot {
    std::string snapshotId;
    std::chrono::system_clock::time_point timestamp;
    std::string operation;
    std::unordered_map<std::string, std::string> registryBackup;
    std::vector<std::string> fileBackups;
    std::unordered_map<std::string, int> processStates;
    bool isValid;
};

struct BackupPriority {
    int frequency;          // How often to create backups
    int retentionDays;      // How long to keep backups
    bool autoRollback;      // Auto-rollback on problems
    std::vector<std::string> criticalFiles;
};

class RecoveryManager {
public:
    RecoveryManager();
    ~RecoveryManager();

    // One-Click Restore
    bool CreateRestorePoint(const std::string& operation);
    bool RestoreSystem();
    bool RestoreFromSnapshot(const std::string& snapshotId);

    // Backups
    bool BackupRegistrySettings();
    bool BackupSystemFiles();
    bool BackupProcessStates();
    bool BackupDriverConfigurations();

    // Restoration
    bool RestoreRegistrySettings(const std::unordered_map<std::string, std::string>& backup);
    bool RestoreSystemFiles(const std::vector<std::string>& fileBackups);
    bool RestoreProcessStates(const std::unordered_map<std::string, int>& processStates);

    // Smart Backup System
    void CreateSmartBackup(const std::string& operationName);
    BackupPriority GetBackupPriority(const std::string& operation);

    // Snapshot management
    std::vector<SystemSnapshot> GetSnapshots() const { return snapshots_; }
    SystemSnapshot FindSnapshot(const std::string& snapshotId);
    void CleanupOldBackups();

    // Status
    int GetSnapshotCount() const { return static_cast<int>(snapshots_.size()); }
    bool HasBackup() const { return !snapshots_.empty(); }

private:
    std::vector<SystemSnapshot> snapshots_;
    std::unordered_map<std::string, BackupPriority> backupPriorities_;

    // Registry backup
    struct RegistryBackupEntry {
        std::string keyPath;
        std::string valueName;
        DWORD valueData;
        DWORD valueType;
    };
    std::vector<RegistryBackupEntry> registryBackups_;

    // Helper methods
    std::string GenerateSnapshotId();
    bool SaveSnapshotToFile(const SystemSnapshot& snapshot);
    SystemSnapshot LoadSnapshotFromFile(const std::string& snapshotId);
    
    // Backup helpers
    bool BackupRegistryKey(const std::string& keyPath);
    bool RestoreRegistryKey(const std::string& keyPath, DWORD value);
};

