#include "power/PowerManager.h"

namespace DeviceManager {

PowerManager::PowerManager() {
    m_maxCapacity = 2000.0; // 默认2kW
}

PowerManager::~PowerManager() {
}

void PowerManager::setDevicePowerProfile(
    const std::string& deviceId,
    const DevicePowerProfile& profile) {
    
    std::lock_guard<std::mutex> lock(m_mutex);
    m_deviceProfiles[deviceId] = profile;
}

DevicePowerProfile PowerManager::getDevicePowerProfile(const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_deviceProfiles.find(deviceId);
    if (it != m_deviceProfiles.end()) {
        return it->second;
    }
    
    // 返回默认配置
    return getDefaultProfile();
}

void PowerManager::setPowerCapacity(double maxCapacity) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_maxCapacity = maxCapacity;
}

PowerCapacity PowerManager::getPowerCapacity() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    PowerCapacity capacity;
    capacity.maxCapacity = m_maxCapacity;
    capacity.currentLoad = calculateCurrentLoad();
    capacity.availableCapacity = m_maxCapacity - capacity.currentLoad;
    
    return capacity;
}

double PowerManager::calculateDevicePower(
    const std::string& deviceId,
    DevicePowerState state) const {
    
    auto profile = getDevicePowerProfile(deviceId);
    
    switch (state) {
        case DevicePowerState::Idle:
            return profile.idlePower;
        case DevicePowerState::BedHeating:
            return profile.bedHeatingPower;
        case DevicePowerState::Printing:
            return profile.printingPower;
        default:
            return profile.idlePower;
    }
}

double PowerManager::calculateTotalPower(
    const std::vector<std::string>& deviceIds,
    const std::map<std::string, DevicePowerState>& states) const {
    
    double totalPower = 0.0;
    
    for (const auto& deviceId : deviceIds) {
        DevicePowerState state;
        
        if (!states.empty()) {
            auto it = states.find(deviceId);
            if (it != states.end()) {
                state = it->second;
            } else {
                state = getDevicePowerState(deviceId);
            }
        } else {
            state = getDevicePowerState(deviceId);
        }
        
        totalPower += calculateDevicePower(deviceId, state);
    }
    
    return totalPower;
}

bool PowerManager::checkPowerCapacity(
    const std::vector<std::string>& deviceIds,
    const std::map<std::string, DevicePowerState>& states) const {
    
    double totalPower = calculateTotalPower(deviceIds, states);
    double currentLoad = getCurrentLoad();
    double availableCapacity = m_maxCapacity - currentLoad;
    
    return totalPower <= availableCapacity;
}

void PowerManager::updateDevicePowerState(
    const std::string& deviceId,
    DevicePowerState state) {
    
    std::lock_guard<std::mutex> lock(m_mutex);
    m_deviceStates[deviceId] = state;
}

DevicePowerState PowerManager::getDevicePowerState(const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_deviceStates.find(deviceId);
    if (it != m_deviceStates.end()) {
        return it->second;
    }
    
    return DevicePowerState::Idle;
}

double PowerManager::getAvailableCapacity() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_maxCapacity - calculateCurrentLoad();
}

double PowerManager::getCurrentLoad() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return calculateCurrentLoad();
}

double PowerManager::calculateCurrentLoad() const {
    double totalLoad = 0.0;
    
    for (const auto& pair : m_deviceStates) {
        auto profile = m_deviceProfiles.find(pair.first);
        if (profile != m_deviceProfiles.end()) {
            totalLoad += calculateDevicePower(pair.first, pair.second);
        } else {
            auto defaultProfile = getDefaultProfile();
            switch (pair.second) {
                case DevicePowerState::Idle:
                    totalLoad += defaultProfile.idlePower;
                    break;
                case DevicePowerState::BedHeating:
                    totalLoad += defaultProfile.bedHeatingPower;
                    break;
                case DevicePowerState::Printing:
                    totalLoad += defaultProfile.printingPower;
                    break;
            }
        }
    }
    
    return totalLoad;
}

DevicePowerProfile PowerManager::getDefaultProfile() const {
    DevicePowerProfile profile;
    profile.bedHeatingPower = 200.0;
    profile.printingPower = 50.0;
    profile.idlePower = 10.0;
    return profile;
}

} // namespace DeviceManager

