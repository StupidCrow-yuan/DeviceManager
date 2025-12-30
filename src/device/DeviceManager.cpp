#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/IDeviceDiscovery.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <thread>

namespace DeviceManager {

DeviceManager::DeviceManager(std::shared_ptr<IDeviceDiscovery> discovery)
    : m_discovery(discovery)
    , m_logPath("device_logs")
{
    // 创建日志目录
    std::filesystem::create_directories(m_logPath);
    
    // 打开日志文件
    std::string logFileName = m_logPath + "/device_manager_" + 
        std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count()) + ".log";
    m_logFile.open(logFileName, std::ios::app);
}

DeviceManager::~DeviceManager() {
    shutdown();
}

bool DeviceManager::initialize() {
    if (!m_discovery) {
        return false;
    }
    
    // 注册发现回调
    m_discovery->registerDiscoveredCallback(
        [this](const DeviceInfo& info) {
            onDeviceDiscovered(info);
        }
    );
    
    m_discovery->registerLostCallback(
        [this](const std::string& deviceId) {
            onDeviceLost(deviceId);
        }
    );
    
    // 开始扫描
    m_discovery->startScanning();
    
    writeLog("DeviceManager initialized");
    return true;
}

void DeviceManager::shutdown() {
    stopMonitoring();
    
    // 断开所有设备
    {
        std::lock_guard<std::mutex> lock(m_devicesMutex);
        for (auto& pair : m_devices) {
            pair.second->disconnect();
            pair.second->stopMonitoring();
        }
        m_devices.clear();
    }
    
    if (m_discovery) {
        m_discovery->stopScanning();
    }
    
    if (m_logFile.is_open()) {
        m_logFile.close();
    }
    
    writeLog("DeviceManager shutdown");
}

bool DeviceManager::registerDevice(std::shared_ptr<IDevice> device) {
    if (!device) {
        return false;
    }
    
    auto info = device->getInfo();
    std::string deviceId = info.deviceId;
    
    {
        std::lock_guard<std::mutex> lock(m_devicesMutex);
        
        if (m_devices.find(deviceId) != m_devices.end()) {
            return false; // 设备已存在
        }
        
        m_devices[deviceId] = device;
        
        // 注册状态回调
        device->registerStateCallback(
            [this](const std::string& id, const DeviceState& state) {
                onDeviceStateChanged(id, state);
            }
        );
    }
    
    writeLog("Device registered: " + deviceId + " (" + info.name + ")");
    return true;
}

bool DeviceManager::unregisterDevice(const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    auto it = m_devices.find(deviceId);
    if (it == m_devices.end()) {
        return false;
    }
    
    it->second->disconnect();
    it->second->stopMonitoring();
    m_devices.erase(it);
    
    // 清除历史记录
    {
        std::lock_guard<std::mutex> historyLock(m_historyMutex);
        m_deviceHistory.erase(deviceId);
    }
    
    writeLog("Device unregistered: " + deviceId);
    return true;
}

std::shared_ptr<IDevice> DeviceManager::getDevice(const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    auto it = m_devices.find(deviceId);
    if (it != m_devices.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<IDevice>> DeviceManager::getAllDevices() {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    std::vector<std::shared_ptr<IDevice>> devices;
    devices.reserve(m_devices.size());
    
    for (const auto& pair : m_devices) {
        devices.push_back(pair.second);
    }
    
    return devices;
}

std::vector<DeviceInfo> DeviceManager::getDeviceInfoList() const {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    std::vector<DeviceInfo> infoList;
    infoList.reserve(m_devices.size());
    
    for (const auto& pair : m_devices) {
        infoList.push_back(pair.second->getInfo());
    }
    
    return infoList;
}

bool DeviceManager::connectDevice(const std::string& deviceId) {
    auto device = getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    bool result = device->connect();
    if (result) {
        writeLog("Device connected: " + deviceId);
    }
    return result;
}

bool DeviceManager::disconnectDevice(const std::string& deviceId) {
    auto device = getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    device->disconnect();
    writeLog("Device disconnected: " + deviceId);
    return true;
}

DeviceState DeviceManager::getDeviceState(const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    auto it = m_devices.find(deviceId);
    if (it != m_devices.end()) {
        return it->second->getState();
    }
    
    DeviceState emptyState;
    emptyState.status = DeviceStatus::Offline;
    return emptyState;
}

std::map<std::string, DeviceState> DeviceManager::getAllDeviceStates() const {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    std::map<std::string, DeviceState> states;
    
    for (const auto& pair : m_devices) {
        states[pair.first] = pair.second->getState();
    }
    
    return states;
}

void DeviceManager::registerStateChangeCallback(
    std::function<void(const std::string&, const DeviceState&)> callback) {
    m_stateCallback = callback;
}

void DeviceManager::startMonitoring() {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    for (auto& pair : m_devices) {
        pair.second->startMonitoring();
    }
    
    writeLog("Started monitoring all devices");
}

void DeviceManager::stopMonitoring() {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    
    for (auto& pair : m_devices) {
        pair.second->stopMonitoring();
    }
    
    writeLog("Stopped monitoring all devices");
}

std::vector<DeviceState> DeviceManager::getDeviceHistory(
    const std::string& deviceId,
    std::chrono::system_clock::time_point startTime,
    std::chrono::system_clock::time_point endTime
) const {
    std::lock_guard<std::mutex> lock(m_historyMutex);
    
    auto it = m_deviceHistory.find(deviceId);
    if (it == m_deviceHistory.end()) {
        return {};
    }
    
    std::vector<DeviceState> result;
    for (const auto& state : it->second) {
        if (state.timestamp >= startTime && state.timestamp <= endTime) {
            result.push_back(state);
        }
    }
    
    return result;
}

void DeviceManager::setLogPath(const std::string& logPath) {
    m_logPath = logPath;
    std::filesystem::create_directories(m_logPath);
}

void DeviceManager::onDeviceDiscovered(const DeviceInfo& deviceInfo) {
    // 当发现新设备时，创建虚拟设备实例
    // 在实际系统中，这里应该根据设备信息创建对应的设备实例
    
    writeLog("Device discovered: " + deviceInfo.deviceId + " (" + deviceInfo.name + ")");
    
    // 创建虚拟设备（实际系统中应该根据设备类型创建真实设备）
    auto device = std::make_shared<VirtualDevice>(deviceInfo);
    registerDevice(device);
    
    // 自动连接并开始监控
    connectDevice(deviceInfo.deviceId);
    device->startMonitoring();
}

void DeviceManager::onDeviceLost(const std::string& deviceId) {
    writeLog("Device lost: " + deviceId);
    unregisterDevice(deviceId);
}

void DeviceManager::onDeviceStateChanged(const std::string& deviceId, const DeviceState& state) {
    // 保存到历史记录
    saveStateToHistory(deviceId, state);
    
    // 调用回调
    if (m_stateCallback) {
        m_stateCallback(deviceId, state);
    }
    
    // 记录日志
    std::stringstream ss;
    ss << "Device state changed: " << deviceId 
       << " Status: " << static_cast<int>(state.status)
       << " Progress: " << state.printProgress << "%";
    writeLog(ss.str());
}

void DeviceManager::saveStateToHistory(const std::string& deviceId, const DeviceState& state) {
    std::lock_guard<std::mutex> lock(m_historyMutex);
    
    auto& history = m_deviceHistory[deviceId];
    history.push_back(state);
    
    // 限制历史记录大小
    if (history.size() > MAX_HISTORY_SIZE) {
        history.erase(history.begin());
    }
}

void DeviceManager::writeLog(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_logMutex);
    
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S")
       << " [" << std::this_thread::get_id() << "] "
       << message << std::endl;
    
    std::string logMessage = ss.str();
    
    // 输出到控制台
    std::cout << logMessage;
    
    // 写入文件
    if (m_logFile.is_open()) {
        m_logFile << logMessage;
        m_logFile.flush();
    }
}

} // namespace DeviceManager

