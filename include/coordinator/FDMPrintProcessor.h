#pragma once

#include "../common/types.h"
#include "../device/IDevice.h"
#include "../device/DeviceManager.h"
#include <memory>
#include <string>
#include <functional>

namespace DeviceManager {

/**
 * @brief FDM打印处理器
 * 
 * 负责FDM（3D打印）设备的打印处理：
 * 1. 设备状态检查
 * 2. 温度预热控制
 * 3. 打印任务执行
 * 4. 打印进度监控
 */
class FDMPrintProcessor {
public:
    FDMPrintProcessor(std::shared_ptr<DeviceManager> deviceManager);
    ~FDMPrintProcessor() = default;
    
    /**
     * @brief 执行FDM打印任务
     * @param deviceId 设备ID
     * @param filePath G-code文件路径
     * @param bedTemp 热床温度（默认60°C）
     * @param nozzleTemp 喷嘴温度（默认210°C）
     * @return 是否成功
     */
    bool executePrint(
        const std::string& deviceId,
        const std::string& filePath,
        double bedTemp = 60.0,
        double nozzleTemp = 210.0
    );
    
    /**
     * @brief 检查设备是否就绪
     * @param deviceId 设备ID
     * @return 是否就绪
     */
    bool isDeviceReady(const std::string& deviceId) const;
    
    /**
     * @brief 预热设备
     * @param deviceId 设备ID
     * @param bedTemp 热床温度
     * @param nozzleTemp 喷嘴温度
     * @param timeoutMs 超时时间（毫秒，默认2分钟）
     * @return 是否成功
     */
    bool warmUpDevice(
        const std::string& deviceId,
        double bedTemp,
        double nozzleTemp,
        int timeoutMs = 120000
    );
    
    /**
     * @brief 暂停打印
     * @param deviceId 设备ID
     * @return 是否成功
     */
    bool pausePrint(const std::string& deviceId);
    
    /**
     * @brief 恢复打印
     * @param deviceId 设备ID
     * @return 是否成功
     */
    bool resumePrint(const std::string& deviceId);
    
    /**
     * @brief 取消打印
     * @param deviceId 设备ID
     * @return 是否成功
     */
    bool cancelPrint(const std::string& deviceId);
    
    /**
     * @brief 获取打印进度
     * @param deviceId 设备ID
     * @return 进度百分比（0-100）
     */
    double getPrintProgress(const std::string& deviceId) const;
    
    /**
     * @brief 等待打印完成
     * @param deviceId 设备ID
     * @param timeoutMs 超时时间（毫秒，默认10分钟）
     * @return 是否成功完成
     */
    bool waitForCompletion(const std::string& deviceId, int timeoutMs = 600000);
    
    /**
     * @brief 注册状态回调
     */
    void registerStatusCallback(std::function<void(const std::string& deviceId, const DeviceState& state)> callback);

private:
    std::shared_ptr<DeviceManager> m_deviceManager;
    std::function<void(const std::string&, const DeviceState&)> m_statusCallback;
    
    // 内部方法
    bool checkDeviceStatus(const std::string& deviceId) const;
    bool ensureDeviceConnected(const std::string& deviceId);
};

} // namespace DeviceManager

