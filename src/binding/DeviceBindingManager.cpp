#include "binding/DeviceBindingManager.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace DeviceManager {

DeviceBindingManager::DeviceBindingManager() {
}

DeviceBindingManager::~DeviceBindingManager() {
}

std::string DeviceBindingManager::bindDevice(
    const std::string& userId,
    const std::string& deviceId,
    const std::string& deviceName,
    bool isOwner) {
    
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    // 检查是否已绑定
    for (const auto& pair : m_bindings) {
        const auto& binding = pair.second;
        if (binding.userId == userId && binding.deviceId == deviceId && binding.isActive) {
            return binding.bindingId; // 已绑定，返回现有绑定ID
        }
    }
    
    // 创建新绑定
    DeviceBinding binding;
    binding.bindingId = generateBindingId();
    binding.deviceId = deviceId;
    binding.userId = userId;
    binding.deviceName = deviceName.empty() ? deviceId : deviceName;
    binding.isOwner = isOwner;
    binding.isActive = true;
    binding.boundAt = std::chrono::system_clock::now();
    binding.lastUsed = binding.boundAt;
    
    m_bindings[binding.bindingId] = binding;
    m_userBindings[userId].push_back(binding.bindingId);
    m_deviceBindings[deviceId].push_back(binding.bindingId);
    
    notifyBindingChange(binding, true);
    
    return binding.bindingId;
}

bool DeviceBindingManager::unbindDevice(const std::string& bindingId) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_bindings.find(bindingId);
    if (it == m_bindings.end()) {
        return false;
    }
    
    auto binding = it->second;
    
    // 从索引中移除
    auto& userBindings = m_userBindings[binding.userId];
    userBindings.erase(
        std::remove(userBindings.begin(), userBindings.end(), bindingId),
        userBindings.end()
    );
    
    auto& deviceBindings = m_deviceBindings[binding.deviceId];
    deviceBindings.erase(
        std::remove(deviceBindings.begin(), deviceBindings.end(), bindingId),
        deviceBindings.end()
    );
    
    m_bindings.erase(it);
    
    notifyBindingChange(binding, false);
    
    return true;
}

bool DeviceBindingManager::unbindDevice(const std::string& userId, const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    for (const auto& pair : m_bindings) {
        const auto& binding = pair.second;
        if (binding.userId == userId && binding.deviceId == deviceId) {
            return unbindDevice(binding.bindingId);
        }
    }
    
    return false;
}

std::vector<DeviceBinding> DeviceBindingManager::getUserDevices(const std::string& userId) const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    std::vector<DeviceBinding> result;
    
    auto it = m_userBindings.find(userId);
    if (it != m_userBindings.end()) {
        for (const auto& bindingId : it->second) {
            auto bindingIt = m_bindings.find(bindingId);
            if (bindingIt != m_bindings.end() && bindingIt->second.isActive) {
                result.push_back(bindingIt->second);
            }
        }
    }
    
    return result;
}

std::vector<DeviceBinding> DeviceBindingManager::getDeviceUsers(const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    std::vector<DeviceBinding> result;
    
    auto it = m_deviceBindings.find(deviceId);
    if (it != m_deviceBindings.end()) {
        for (const auto& bindingId : it->second) {
            auto bindingIt = m_bindings.find(bindingId);
            if (bindingIt != m_bindings.end() && bindingIt->second.isActive) {
                result.push_back(bindingIt->second);
            }
        }
    }
    
    return result;
}

bool DeviceBindingManager::isDeviceBoundToUser(const std::string& userId, const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    for (const auto& pair : m_bindings) {
        const auto& binding = pair.second;
        if (binding.userId == userId && binding.deviceId == deviceId && binding.isActive) {
            return true;
        }
    }
    
    return false;
}

DeviceBinding DeviceBindingManager::getBinding(const std::string& bindingId) const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_bindings.find(bindingId);
    if (it != m_bindings.end()) {
        return it->second;
    }
    
    DeviceBinding empty;
    empty.bindingId = "";
    return empty;
}

DeviceBinding DeviceBindingManager::getBinding(const std::string& userId, const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    for (const auto& pair : m_bindings) {
        const auto& binding = pair.second;
        if (binding.userId == userId && binding.deviceId == deviceId) {
            return binding;
        }
    }
    
    DeviceBinding empty;
    empty.bindingId = "";
    return empty;
}

bool DeviceBindingManager::updateDeviceName(const std::string& bindingId, const std::string& newName) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_bindings.find(bindingId);
    if (it != m_bindings.end()) {
        it->second.deviceName = newName;
        return true;
    }
    
    return false;
}

bool DeviceBindingManager::setBindingActive(const std::string& bindingId, bool active) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_bindings.find(bindingId);
    if (it != m_bindings.end()) {
        it->second.isActive = active;
        return true;
    }
    
    return false;
}

void DeviceBindingManager::updateLastUsed(const std::string& userId, const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    for (auto& pair : m_bindings) {
        auto& binding = pair.second;
        if (binding.userId == userId && binding.deviceId == deviceId) {
            binding.lastUsed = std::chrono::system_clock::now();
            break;
        }
    }
}

void DeviceBindingManager::registerBindingChangeCallback(
    std::function<void(const DeviceBinding&, bool)> callback) {
    m_bindingCallback = callback;
}

std::vector<DeviceBinding> DeviceBindingManager::getAllBindings() const {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    std::vector<DeviceBinding> result;
    result.reserve(m_bindings.size());
    
    for (const auto& pair : m_bindings) {
        result.push_back(pair.second);
    }
    
    return result;
}

void DeviceBindingManager::clearUserBindings(const std::string& userId) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_userBindings.find(userId);
    if (it != m_userBindings.end()) {
        for (const auto& bindingId : it->second) {
            auto bindingIt = m_bindings.find(bindingId);
            if (bindingIt != m_bindings.end()) {
                notifyBindingChange(bindingIt->second, false);
                m_bindings.erase(bindingIt);
            }
        }
        m_userBindings.erase(it);
    }
}

void DeviceBindingManager::clearDeviceBindings(const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_bindingsMutex);
    
    auto it = m_deviceBindings.find(deviceId);
    if (it != m_deviceBindings.end()) {
        for (const auto& bindingId : it->second) {
            auto bindingIt = m_bindings.find(bindingId);
            if (bindingIt != m_bindings.end()) {
                notifyBindingChange(bindingIt->second, false);
                m_bindings.erase(bindingIt);
            }
        }
        m_deviceBindings.erase(it);
    }
}

std::string DeviceBindingManager::generateBindingId() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << "bind_" << std::put_time(std::localtime(&time_t), "%Y%m%d%H%M%S");
    
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);
    ss << "_" << dis(gen);
    
    return ss.str();
}

void DeviceBindingManager::notifyBindingChange(const DeviceBinding& binding, bool isAdded) {
    if (m_bindingCallback) {
        m_bindingCallback(binding, isAdded);
    }
}

} // namespace DeviceManager

