#pragma once

#include "../common/types.h"
#include "../device/IDevice.h"
#include "../device/DeviceManager.h"
#include <memory>
#include <string>
#include <functional>

namespace DeviceManager {

/**
 * @brief UV打印处理器
 * 
 * 负责UV打印设备的打印处理：
 * 1. 设备状态检查
 * 2. 墨量检查
 * 3. 平台准备
 * 4. 打印任务执行
 * 5. 固化灯控制
 */
class UVPrintProcessor {
public:
    UVPrintProcessor(std::shared_ptr<DeviceManager> deviceManager);
    ~UVPrintProcessor() = default;
    
    /**
     * @brief 执行UV打印任务
     * @param deviceId 设备ID
     * @param filePath 打印文件路径
     * @param platformHeight 平台高度（mm，默认10mm）
     * @param curingIntensity 固化强度（0-100，默认100）
     * @param curingTimeMs 固化时间（毫秒，默认5000ms）
     * @return 是否成功
     */
    bool executePrint(
        const std::string& deviceId,
        const std::string& filePath,
        double platformHeight = 10.0,
        double curingIntensity = 100.0,
        int curingTimeMs = 5000
    );
    
    /**
     * @brief 检查设备是否就绪
     * @param deviceId 设备ID
     * @return 是否就绪
     */
    bool isDeviceReady(const std::string& deviceId) const;
    
    /**
     * @brief 检查墨量
     * @param deviceId 设备ID
     * @param minInkLevel 最小墨量阈值（默认10%）
     * @return 是否充足
     */
    bool checkInkLevel(const std::string& deviceId, double minInkLevel = 10.0) const;
    
    /**
     * @brief 准备平台
     * @param deviceId 设备ID
     * @param height 平台高度（mm）
     * @param timeoutMs 超时时间（毫秒，默认5秒）
     * @return 是否成功
     */
    bool preparePlatform(
        const std::string& deviceId,
        double height,
        int timeoutMs = 5000
    );
    
    /**
     * @brief 激活固化灯
     * @param deviceId 设备ID
     * @param intensity 强度（0-100）
     * @param durationMs 持续时间（毫秒）
     * @return 是否成功
     */
    bool activateCuringLamp(
        const std::string& deviceId,
        double intensity,
        int durationMs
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

