#pragma once

#include "../common/types.h"
#include "../network/NetworkAgent.h"
#include "IDevice.h"
#include <memory>
#include <string>
#include <map>
#include <chrono>
#include <mutex>
#include <vector>

namespace DeviceManager {

// 前向声明
class DeviceManager;

/**
 * @brief 设备子系统基类
 * 
 * 每个子系统负责设备的一个功能模块
 */
class IDeviceSubsystem {
public:
    virtual ~IDeviceSubsystem() = default;
    
    /**
     * @brief 解析状态JSON
     */
    virtual void parseState(const std::string& jsonStr) = 0;
    
    /**
     * @brief 获取状态JSON
     */
    virtual std::string getStateJson() const = 0;
    
    /**
     * @brief 重置状态
     */
    virtual void reset() = 0;
};

/**
 * @brief 设备对象
 * 
 * 表示一个打印机设备
 * 包含多个子系统，负责设备状态管理和控制
 */
class MachineObject {
public:
    MachineObject(DeviceManager* manager, 
                  NetworkAgent* agent,
                  const DeviceInfo& info);
    virtual ~MachineObject();

    // ========== 设备基本信息 ==========
    
    /**
     * @brief 获取设备信息
     */
    DeviceInfo getInfo() const;
    
    /**
     * @brief 获取设备ID
     */
    std::string getDeviceId() const;
    
    /**
     * @brief 获取设备名称
     */
    std::string getDeviceName() const;
    
    /**
     * @brief 设置设备名称
     */
    void setDeviceName(const std::string& name);
    
    /**
     * @brief 获取设备IP
     */
    std::string getDeviceIp() const;
    
    /**
     * @brief 设置设备IP
     */
    void setDeviceIp(const std::string& ip);

    // ========== 连接管理 ==========
    
    /**
     * @brief 检查是否为LAN模式设备
     */
    bool isLanModePrinter() const;
    
    /**
     * @brief 检查是否为Cloud模式设备
     */
    bool isCloudModePrinter() const;
    
    /**
     * @brief 获取访问码
     */
    std::string getAccessCode() const;
    
    /**
     * @brief 设置访问码
     */
    void setAccessCode(const std::string& code);
    
    /**
     * @brief 检查是否有访问权限
     */
    bool hasAccessRight() const;
    
    /**
     * @brief 检查是否有最近的云消息
     */
    bool hasRecentCloudMessage() const;
    
    /**
     * @brief 检查是否有最近的本地消息
     */
    bool hasRecentLanMessage() const;

    // ========== 状态更新 ==========
    
    /**
     * @brief 更新设备状态（从JSON）
     * @param jsonStr JSON格式的状态数据
     */
    void update(const std::string& jsonStr);
    
    /**
     * @brief 获取当前设备状态
     */
    DeviceState getState() const;
    
    /**
     * @brief 获取设备状态（完整信息）
     */
    DeviceState getFullState() const;

    // ========== 控制命令 ==========
    
    /**
     * @brief 轴控制命令
     */
    bool commandAxisControl(const std::string& axis, double value);
    
    /**
     * @brief 设置热床温度
     */
    bool commandBedTemperature(double temperature);
    
    /**
     * @brief 设置喷嘴温度
     */
    bool commandNozzleTemperature(double temperature);
    
    /**
     * @brief 控制风扇
     */
    bool commandFanControl(int fanId, double speed);
    
    /**
     * @brief 控制灯光
     */
    bool commandLampControl(bool on, double intensity = 100.0);
    
    /**
     * @brief 开始打印
     */
    bool commandStartPrint(const std::string& filePath);
    
    /**
     * @brief 暂停打印
     */
    bool commandPausePrint();
    
    /**
     * @brief 恢复打印
     */
    bool commandResumePrint();
    
    /**
     * @brief 取消打印
     */
    bool commandCancelPrint();

    // ========== 设备子系统访问 ==========
    
    /**
     * @brief 获取子系统（模板方法）
     */
    template<typename T>
    std::shared_ptr<T> getSubsystem() const {
        auto it = m_subsystems.find(typeid(T).name());
        if (it != m_subsystems.end()) {
            return std::dynamic_pointer_cast<T>(it->second);
        }
        return nullptr;
    }

    // ========== 网络代理访问 ==========
    
    /**
     * @brief 获取网络代理
     */
    NetworkAgent* getNetworkAgent() const;

private:
    DeviceManager* m_manager;
    NetworkAgent* m_agent;
    
    // 设备信息
    DeviceInfo m_info;
    DeviceState m_state;
    
    // 访问码
    std::string m_accessCode;
    std::string m_userAccessCode;
    
    // 消息时间戳
    std::chrono::system_clock::time_point m_lastCloudMessageTime;
    std::chrono::system_clock::time_point m_lastLanMessageTime;
    
    // 设备子系统
    std::map<std::string, std::shared_ptr<IDeviceSubsystem>> m_subsystems;
    
    // 线程安全
    mutable std::mutex m_mutex;
    
    // 序列ID（用于命令）
    static int m_sequenceId;
    
    // 内部方法
    void parseJsonState(const std::string& jsonStr);
    void updateSubsystems(const std::string& jsonStr);
    bool sendCommand(const std::string& command, const std::map<std::string, std::string>& params);
    int getNextSequenceId();
};

} // namespace DeviceManager

