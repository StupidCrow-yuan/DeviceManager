#include "discovery/DeviceDiscovery.h"
#include <iostream>
#include <algorithm>

namespace DeviceManager {

DeviceDiscovery::DeviceDiscovery() {
}

DeviceDiscovery::~DeviceDiscovery() {
    stopScanning();
}

void DeviceDiscovery::startScanning() {
    if (m_scanning) {
        return;
    }
    
    m_scanning = true;
    m_scanThread = std::thread(&DeviceDiscovery::scanLoop, this);
}

void DeviceDiscovery::stopScanning() {
    if (!m_scanning) {
        return;
    }
    
    m_scanning = false;
    if (m_scanThread.joinable()) {
        m_scanThread.join();
    }
}

bool DeviceDiscovery::isScanning() const {
    return m_scanning;
}

void DeviceDiscovery::registerDiscoveredCallback(DeviceDiscoveredCallback callback) {
    m_discoveredCallback = callback;
}

void DeviceDiscovery::registerLostCallback(DeviceLostCallback callback) {
    m_lostCallback = callback;
}

bool DeviceDiscovery::addDeviceManually(const DeviceInfo& info) {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    // 检查是否已存在
    if (m_discoveredDevices.find(info.deviceId) != m_discoveredDevices.end()) {
        return false;
    }
    
    DeviceInfo deviceInfo = info;
    deviceInfo.lastSeen = std::chrono::system_clock::now();
    
    m_discoveredDevices[info.deviceId] = deviceInfo;
    m_deviceLastSeen[info.deviceId] = deviceInfo.lastSeen;
    
    onDeviceDiscovered(deviceInfo);
    return true;
}

void DeviceDiscovery::addVirtualDevice(const DeviceInfo& deviceInfo) {
    addDeviceManually(deviceInfo);
}

std::vector<DeviceInfo> DeviceDiscovery::getDiscoveredDevices() const {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    std::vector<DeviceInfo> devices;
    devices.reserve(m_discoveredDevices.size());
    
    for (const auto& pair : m_discoveredDevices) {
        devices.push_back(pair.second);
    }
    
    return devices;
}

void DeviceDiscovery::clearDiscoveredDevices() {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    m_discoveredDevices.clear();
    m_deviceLastSeen.clear();
}

void DeviceDiscovery::scanLoop() {
    while (m_scanning) {
        // 扫描mDNS/Bonjour
        scanMDNS();
        
        // 扫描USB设备
        scanUSB();
        
        // 检查设备超时
        checkDeviceTimeout();
        
        // 等待下次扫描
        std::this_thread::sleep_for(std::chrono::seconds(SCAN_INTERVAL));
    }
}

void DeviceDiscovery::scanMDNS() {
    // 模拟mDNS/Bonjour扫描
    // 在实际实现中，这里会使用mDNS库（如avahi、bonjour等）
    // 为了演示，我们模拟发现一些设备
    
    // 注意：实际实现应该使用真正的mDNS库
    // 例如：使用 avahi-client (Linux) 或 dns_sd (macOS/Windows)
}

void DeviceDiscovery::scanUSB() {
    // 模拟USB设备扫描
    // 在实际实现中，这里会枚举USB设备
    // 例如：使用 libusb 库
}

void DeviceDiscovery::checkDeviceTimeout() {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    auto now = std::chrono::system_clock::now();
    std::vector<std::string> devicesToRemove;
    
    for (const auto& pair : m_deviceLastSeen) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            now - pair.second
        ).count();
        
        if (elapsed > DEVICE_TIMEOUT) {
            devicesToRemove.push_back(pair.first);
        }
    }
    
    for (const auto& deviceId : devicesToRemove) {
        m_discoveredDevices.erase(deviceId);
        m_deviceLastSeen.erase(deviceId);
        onDeviceLost(deviceId);
    }
}

void DeviceDiscovery::onDeviceDiscovered(const DeviceInfo& deviceInfo) {
    if (m_discoveredCallback) {
        m_discoveredCallback(deviceInfo);
    }
}

void DeviceDiscovery::onDeviceLost(const std::string& deviceId) {
    if (m_lostCallback) {
        m_lostCallback(deviceId);
    }
}

} // namespace DeviceManager

