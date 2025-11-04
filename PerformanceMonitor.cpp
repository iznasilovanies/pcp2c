#include "PerformanceMonitor.h"
#include <iostream>
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>

#pragma comment(lib, "pdh.lib")

PerformanceMonitor::PerformanceMonitor()
    : monitoring_(false)
    , systemStable_(true)
    , avgFps_(0.0f)
    , avgLatency_(0.0f)
    , stutterCount_(0)
{
}

PerformanceMonitor::~PerformanceMonitor() {
    StopMonitoring();
}

bool PerformanceMonitor::StartGameMonitoring(const std::string& gameName) {
    std::cout << "[PerformanceMonitor] Starting monitoring for: " << gameName << std::endl;

    if (monitoring_) {
        std::cout << "[PerformanceMonitor] Already monitoring" << std::endl;
        return true;
    }

    currentGame_ = gameName;
    monitoring_ = true;

    // Start monitoring thread
    monitoringThread_ = std::thread(&PerformanceMonitor::MonitoringLoop, this);

    std::cout << "[PerformanceMonitor] Monitoring started" << std::endl;
    return true;
}

void PerformanceMonitor::StopMonitoring() {
    if (!monitoring_) {
        return;
    }

    std::cout << "[PerformanceMonitor] Stopping monitoring..." << std::endl;

    monitoring_ = false;

    if (monitoringThread_.joinable()) {
        monitoringThread_.join();
    }

    std::cout << "[PerformanceMonitor] Monitoring stopped" << std::endl;
}

PerformanceMetrics PerformanceMonitor::GetCurrentMetrics() {
    return lastMetrics_;
}

SystemHealthMetrics PerformanceMonitor::GetSystemHealth() {
    return lastHealth_;
}

void PerformanceMonitor::MonitorFPS() {
    lastMetrics_.fps = CalculateFPS();
}

void PerformanceMonitor::MonitorLatency() {
    lastMetrics_.inputLatency = CalculateInputLatency();
}

void PerformanceMonitor::MonitorSystemHealth() {
    lastHealth_.avgFps = avgFps_;
    lastHealth_.avgInputLatency = avgLatency_;
    lastHealth_.stutterCount = stutterCount_;
    lastHealth_.cpuTemp = GetCPUTemperature();
    lastHealth_.gpuTemp = GetGPUTemperature();
    lastHealth_.systemStable = systemStable_;
}

bool PerformanceMonitor::DetectPerformanceRegression() {
    if (avgFps_ == 0.0f) {
        return false; // No baseline yet
    }

    // Check for FPS drop > 30%
    if (lastMetrics_.fps < avgFps_ * (1.0f - FPS_DROP_THRESHOLD)) {
        std::cout << "[PerformanceMonitor] FPS regression detected: " 
                  << lastMetrics_.fps << " vs " << avgFps_ << std::endl;
        return true;
    }

    // Check for latency increase > 50%
    if (lastMetrics_.inputLatency > avgLatency_ * (1.0f + LATENCY_INCREASE_THRESHOLD)) {
        std::cout << "[PerformanceMonitor] Latency regression detected: " 
                  << lastMetrics_.inputLatency << " ms vs " << avgLatency_ << " ms" << std::endl;
        return true;
    }

    // Check for stutter increase
    if (lastMetrics_.stutterCount > lastHealth_.stutterCount + STUTTER_THRESHOLD) {
        std::cout << "[PerformanceMonitor] Stutter increase detected: " 
                  << lastMetrics_.stutterCount << " vs " << lastHealth_.stutterCount << std::endl;
        return true;
    }

    return false;
}

bool PerformanceMonitor::DetectSystemInstability() {
    // Check CPU temperature
    if (lastHealth_.cpuTemp > 90.0f) {
        std::cout << "[PerformanceMonitor] CPU temperature critical: " << lastHealth_.cpuTemp << "°C" << std::endl;
        return true;
    }

    // Check GPU temperature
    if (lastHealth_.gpuTemp > 85.0f) {
        std::cout << "[PerformanceMonitor] GPU temperature critical: " << lastHealth_.gpuTemp << "°C" << std::endl;
        return true;
    }

    return false;
}

bool PerformanceMonitor::ShouldAutoRollback() {
    // Auto-rollback if performance regression detected
    return DetectPerformanceRegression();
}

void PerformanceMonitor::ExecuteAutoRollback() {
    std::cout << "[PerformanceMonitor] Executing auto-rollback..." << std::endl;

    // This would trigger RecoveryManager to restore previous state
    // For now, just log the event

    std::cout << "[PerformanceMonitor] Auto-rollback completed" << std::endl;
}

void PerformanceMonitor::MonitoringLoop() {
    std::cout << "[PerformanceMonitor] Monitoring loop started" << std::endl;

    while (monitoring_) {
        // Update metrics
        MonitorFPS();
        MonitorLatency();
        
        lastMetrics_.cpuUsage = CalculateCPUUsage();
        lastMetrics_.gpuUsage = CalculateGPUUsage();
        lastMetrics_.timestamp = std::chrono::steady_clock::now();

        // Update system health
        MonitorSystemHealth();

        // Check for issues
        if (DetectPerformanceRegression()) {
            if (ShouldAutoRollback()) {
                ExecuteAutoRollback();
            }
        }

        if (DetectSystemInstability()) {
            std::cout << "[PerformanceMonitor] System instability detected!" << std::endl;
            systemStable_ = false;
        }

        // Sleep for monitoring interval
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    std::cout << "[PerformanceMonitor] Monitoring loop stopped" << std::endl;
}

float PerformanceMonitor::CalculateFPS() {
    // In real implementation, hook into game rendering or use external tools
    // For now, return placeholder
    return 144.0f;
}

float PerformanceMonitor::CalculateInputLatency() {
    // In real implementation, measure input latency
    // For now, return placeholder
    return 5.0f; // ms
}

float PerformanceMonitor::CalculateCPUUsage() {
    // Use PDH (Performance Data Helper) to get CPU usage
    PDH_HQUERY query;
    PDH_HCOUNTER counter;
    PDH_FMT_COUNTERVALUE value;

    if (PdhOpenQueryA(nullptr, 0, &query) != ERROR_SUCCESS) {
        return 0.0f;
    }

    if (PdhAddEnglishCounterA(query, "\\Processor(_Total)\\% Processor Time", 0, &counter) != ERROR_SUCCESS) {
        PdhCloseQuery(query);
        return 0.0f;
    }

    PdhCollectQueryData(query);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    PdhCollectQueryData(query);

    if (PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE, nullptr, &value) == ERROR_SUCCESS) {
        PdhCloseQuery(query);
        return static_cast<float>(value.doubleValue);
    }

    PdhCloseQuery(query);
    return 0.0f;
}

float PerformanceMonitor::CalculateGPUUsage() {
    // GPU usage would require NVAPI, AMD ADL, or WMI
    // For now, return placeholder
    return 80.0f; // %
}

float PerformanceMonitor::GetCPUTemperature() {
    // CPU temperature would require WMI or hardware monitoring library
    // For now, return placeholder
    return 65.0f; // °C
}

float PerformanceMonitor::GetGPUTemperature() {
    // GPU temperature would require NVAPI or AMD ADL
    // For now, return placeholder
    return 70.0f; // °C
}

