#pragma once

#include "../common/types.h"
#include <memory>
#include <map>
#include <vector>
#include <mutex>
#include <string>

namespace DeviceManager {

/**
 * @brief 电源管理器
 * 
 * 负责管理设备电源：
 * 1. 设备功耗配置
 * 2. 电源容量管理
 * 3. 功耗计算
 * 4. 电源过载保护
 */
class PowerManager {
public:
    PowerManager();
    ~PowerManager();
    
    /**
     * @brief 设置设备功耗配置
     */
    void setDevicePowerProfile(
        const std::string& deviceId,
        const DevicePowerProfile& profile
    );
    
    /**
     * @brief 获取设备功耗配置
     */
    DevicePowerProfile getDevicePowerProfile(const std::string& deviceId) const;
    
    /**
     * @brief 设置电源容量
     */
    void setPowerCapacity(double maxCapacity);
    
    /**
     * @brief 获取电源容量信息
     */
    PowerCapacity getPowerCapacity() const;
    
    /**
     * @brief 计算设备当前功耗
     * @param deviceId 设备ID
     * @param state 设备功耗状态
     * @return 功耗（W）
     */
    double calculateDevicePower(
        const std::string& deviceId,
        DevicePowerState state
    ) const;
    
    /**
     * @brief 计算总功耗
     * @param deviceIds 设备ID列表
     * @param states 设备状态列表（可选，如果为空则使用当前状态）
     * @return 总功耗（W）
     */
    double calculateTotalPower(
        const std::vector<std::string>& deviceIds,
        const std::map<std::string, DevicePowerState>& states = {}
    ) const;
    
    /**
     * @brief 检查电源容量
     * @param deviceIds 设备ID列表
     * @param states 设备状态列表（可选）
     * @return 是否足够
     */
    bool checkPowerCapacity(
        const std::vector<std::string>& deviceIds,
        const std::map<std::string, DevicePowerState>& states = {}
    ) const;
    
    /**
     * @brief 更新设备功耗状态
     */
    void updateDevicePowerState(
        const std::string& deviceId,
        DevicePowerState state
    );
    
    /**
     * @brief 获取设备功耗状态
     */
    DevicePowerState getDevicePowerState(const std::string& deviceId) const;
    
    /**
     * @brief 获取可用容量
     */
    double getAvailableCapacity() const;
    
    /**
     * @brief 获取当前负载
     */
    double getCurrentLoad() const;

private:
    mutable std::mutex m_mutex;
    std::map<std::string, DevicePowerProfile> m_deviceProfiles;
    std::map<std::string, DevicePowerState> m_deviceStates;
    double m_maxCapacity = 2000.0;
    
    double calculateCurrentLoad() const;
    DevicePowerProfile getDefaultProfile() const;
};

} // namespace DeviceManager

