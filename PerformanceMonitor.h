#pragma once

#include <string>
#include <atomic>
#include <thread>
#include <memory>
#include <chrono>

struct PerformanceMetrics {
    float fps;
    float frameTime;        // ms
    float inputLatency;     // ms
    float cpuUsage;         // %
    float gpuUsage;         // %
    float ramUsage;         // MB
    int stutterCount;
    std::chrono::steady_clock::time_point timestamp;
};

struct SystemHealthMetrics {
    float avgFps;
    float maxFrameTime;
    float avgInputLatency;
    float cpuTemp;          // Celsius
    float gpuTemp;          // Celsius
    int stutterCount;
    bool systemStable;
};

class PerformanceMonitor {
public:
    PerformanceMonitor();
    ~PerformanceMonitor();

    // Monitoring control
    bool StartGameMonitoring(const std::string& gameName);
    void StopMonitoring();
    bool IsMonitoring() const { return monitoring_; }

    // Metrics access
    PerformanceMetrics GetCurrentMetrics();
    SystemHealthMetrics GetSystemHealth();

    // FPS monitoring
    void MonitorFPS();
    float GetAverageFPS() const { return avgFps_; }
    
    // Latency monitoring
    void MonitorLatency();
    float GetAverageLatency() const { return avgLatency_; }

    // System health
    void MonitorSystemHealth();
    bool IsSystemStable() const { return systemStable_; }

    // Smart Watchdog
    bool DetectPerformanceRegression();
    bool DetectSystemInstability();
    bool ShouldAutoRollback();
    void ExecuteAutoRollback();

private:
    std::atomic<bool> monitoring_;
    std::atomic<bool> systemStable_;
    std::thread monitoringThread_;
    
    std::string currentGame_;
    PerformanceMetrics lastMetrics_;
    SystemHealthMetrics lastHealth_;
    
    float avgFps_;
    float avgLatency_;
    int stutterCount_;

    // Monitoring loop
    void MonitoringLoop();

    // Metrics calculation
    float CalculateFPS();
    float CalculateInputLatency();
    float CalculateCPUUsage();
    float CalculateGPUUsage();
    float GetCPUTemperature();
    float GetGPUTemperature();

    // Watchdog thresholds
    static constexpr float FPS_DROP_THRESHOLD = 0.3f;      // 30% drop
    static constexpr float LATENCY_INCREASE_THRESHOLD = 0.5f; // 50% increase
    static constexpr int STUTTER_THRESHOLD = 5;            // 5 additional stutters
};

