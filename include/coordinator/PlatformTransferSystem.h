#pragma once

#include "../common/types.h"
#include <string>
#include <memory>

namespace DeviceManager {

// 平台位置信息
struct PlatformPosition {
    double x = 0.0;      // X坐标（mm）
    double y = 0.0;      // Y坐标（mm）
    double z = 0.0;      // Z坐标（mm）
    double rotation = 0.0; // 旋转角度（度）
    bool isValid = false;  // 位置是否有效
};

/**
 * @brief 平台传输系统
 * 
 * 用于双设备混合打印模式，负责在FDM和UV设备之间传输打印平台
 * 
 * 功能：
 * 1. 平台从FDM设备移动到UV设备
 * 2. 平台从UV设备移动回FDM设备
 * 3. 验证平台位置
 * 4. 平台位置校准
 */
class PlatformTransferSystem {
public:
    PlatformTransferSystem();
    ~PlatformTransferSystem() = default;
    
    /**
     * @brief 传输平台从FDM设备到UV设备
     * @param fdmDeviceId FDM设备ID
     * @param uvDeviceId UV设备ID
     * @return 是否成功
     */
    bool transferToUV(const std::string& fdmDeviceId, const std::string& uvDeviceId);
    
    /**
     * @brief 传输平台从UV设备到FDM设备
     * @param uvDeviceId UV设备ID
     * @param fdmDeviceId FDM设备ID
     * @return 是否成功
     */
    bool transferToFDM(const std::string& uvDeviceId, const std::string& fdmDeviceId);
    
    /**
     * @brief 验证平台位置
     * @param deviceId 目标设备ID
     * @param expectedPosition 期望位置
     * @param tolerance 容差（mm，默认0.5mm）
     * @return 是否在正确位置
     */
    bool verifyPlatformPosition(
        const std::string& deviceId,
        const PlatformPosition& expectedPosition,
        double tolerance = 0.5
    ) const;
    
    /**
     * @brief 获取平台当前位置
     * @param deviceId 设备ID
     * @return 平台位置
     */
    PlatformPosition getPlatformPosition(const std::string& deviceId) const;
    
    /**
     * @brief 校准平台位置
     * @param deviceId 设备ID
     * @return 是否成功
     */
    bool calibratePlatform(const std::string& deviceId);
    
    /**
     * @brief 检查平台传输系统是否可用
     * @return 是否可用
     */
    bool isAvailable() const;

private:
    bool m_available = false;  // 系统是否可用（实际实现中需要检查硬件）
    
    // 内部方法
    bool performTransfer(const std::string& fromDeviceId, const std::string& toDeviceId);
    PlatformPosition calculateTargetPosition(const std::string& deviceId) const;
};

} // namespace DeviceManager

