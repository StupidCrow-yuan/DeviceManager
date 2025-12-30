#pragma once

#include "../common/types.h"
#include <functional>
#include <vector>
#include <memory>

namespace DeviceManager {

// 设备发现回调
using DeviceDiscoveredCallback = std::function<void(const DeviceInfo& deviceInfo)>;
using DeviceLostCallback = std::function<void(const std::string& deviceId)>;

/**
 * @brief 设备发现接口
 * 
 * 支持多种发现方式：
 * - mDNS/Bonjour（局域网自动发现）
 * - USB设备扫描
 * - 手动添加（IP/MAC/Serial）
 */
class IDeviceDiscovery {
public:
    virtual ~IDeviceDiscovery() = default;
    
    /**
     * @brief 开始扫描设备
     */
    virtual void startScanning() = 0;
    
    /**
     * @brief 停止扫描
     */
    virtual void stopScanning() = 0;
    
    /**
     * @brief 是否正在扫描
     */
    virtual bool isScanning() const = 0;
    
    /**
     * @brief 注册设备发现回调
     */
    virtual void registerDiscoveredCallback(DeviceDiscoveredCallback callback) = 0;
    
    /**
     * @brief 注册设备丢失回调
     */
    virtual void registerLostCallback(DeviceLostCallback callback) = 0;
    
    /**
     * @brief 手动添加设备
     * @param info 设备信息
     * @return 是否成功
     */
    virtual bool addDeviceManually(const DeviceInfo& info) = 0;
    
    /**
     * @brief 获取已发现的设备列表
     */
    virtual std::vector<DeviceInfo> getDiscoveredDevices() const = 0;
    
    /**
     * @brief 清除已发现的设备列表
     */
    virtual void clearDiscoveredDevices() = 0;
};

} // namespace DeviceManager

