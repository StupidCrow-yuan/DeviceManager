#pragma once

#include "IDeviceDiscovery.h"
#include <thread>
#include <atomic>
#include <mutex>
#include <map>
#include <chrono>

namespace DeviceManager {

/**
 * @brief 设备发现实现
 * 
 * 实现多种发现方式：
 * 1. mDNS/Bonjour 服务发现（模拟）
 * 2. USB设备扫描（模拟）
 * 3. 手动添加
 */
class DeviceDiscovery : public IDeviceDiscovery {
public:
    DeviceDiscovery();
    virtual ~DeviceDiscovery();
    
    void startScanning() override;
    void stopScanning() override;
    bool isScanning() const override;
    
    void registerDiscoveredCallback(DeviceDiscoveredCallback callback) override;
    void registerLostCallback(DeviceLostCallback callback) override;
    
    bool addDeviceManually(const DeviceInfo& info) override;
    
    std::vector<DeviceInfo> getDiscoveredDevices() const override;
    void clearDiscoveredDevices() override;
    
    /**
     * @brief 添加虚拟设备用于测试（模拟mDNS发现）
     */
    void addVirtualDevice(const DeviceInfo& deviceInfo);

private:
    std::atomic<bool> m_scanning{false};
    std::thread m_scanThread;
    
    mutable std::mutex m_devicesMutex;
    std::map<std::string, DeviceInfo> m_discoveredDevices;
    std::map<std::string, std::chrono::system_clock::time_point> m_deviceLastSeen;
    
    DeviceDiscoveredCallback m_discoveredCallback;
    DeviceLostCallback m_lostCallback;
    
    // 扫描间隔（秒）
    static constexpr int SCAN_INTERVAL = 5;
    static constexpr int DEVICE_TIMEOUT = 30; // 设备超时时间（秒）
    
    void scanLoop();
    void scanMDNS();
    void scanUSB();
    void checkDeviceTimeout();
    
    void onDeviceDiscovered(const DeviceInfo& deviceInfo);
    void onDeviceLost(const std::string& deviceId);
};

} // namespace DeviceManager

