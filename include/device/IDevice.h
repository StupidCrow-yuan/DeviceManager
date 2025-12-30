#pragma once

#include "../common/types.h"
#include <functional>
#include <memory>
#include <future>

namespace DeviceManager {

// 设备状态变化回调
using StateChangeCallback = std::function<void(const std::string& deviceId, const DeviceState& state)>;

/**
 * @brief 设备接口抽象类
 * 
 * 所有设备（真实设备或虚拟设备）都需要实现此接口
 * 参考 Bambu Studio 和 Cura 的设备抽象设计
 */
class IDevice {
public:
    virtual ~IDevice() = default;
    
    // ========== 设备基本信息 ==========
    
    /**
     * @brief 获取设备信息
     */
    virtual DeviceInfo getInfo() const = 0;
    
    /**
     * @brief 获取设备当前状态
     */
    virtual DeviceState getState() const = 0;
    
    /**
     * @brief 获取设备类型
     */
    virtual DeviceType getType() const = 0;
    
    // ========== 连接管理 ==========
    
    /**
     * @brief 连接到设备
     * @return 是否连接成功
     */
    virtual bool connect() = 0;
    
    /**
     * @brief 断开连接
     */
    virtual void disconnect() = 0;
    
    /**
     * @brief 检查设备是否在线
     */
    virtual bool isOnline() const = 0;
    
    // ========== 打印控制 ==========
    
    /**
     * @brief 开始打印任务
     * @param filePath 文件路径
     * @return 是否成功
     */
    virtual std::future<bool> startPrint(const std::string& filePath) = 0;
    
    /**
     * @brief 暂停打印
     */
    virtual bool pausePrint() = 0;
    
    /**
     * @brief 恢复打印
     */
    virtual bool resumePrint() = 0;
    
    /**
     * @brief 取消打印
     */
    virtual bool cancelPrint() = 0;
    
    /**
     * @brief 获取打印进度（0-100）
     */
    virtual double getPrintProgress() const = 0;
    
    // ========== 温度控制（FDM设备） ==========
    
    /**
     * @brief 设置热床温度
     */
    virtual bool setBedTemperature(double temperature) = 0;
    
    /**
     * @brief 设置喷嘴温度
     */
    virtual bool setNozzleTemperature(double temperature) = 0;
    
    /**
     * @brief 预热到指定温度
     */
    virtual std::future<bool> preheat(double bedTemp, double nozzleTemp) = 0;
    
    // ========== UV设备特定控制 ==========
    
    /**
     * @brief 控制固化灯
     * @param on 是否开启
     * @param intensity 强度 0-100
     */
    virtual bool controlCuringLamp(bool on, double intensity = 100.0) = 0;
    
    /**
     * @brief 控制平台升降
     * @param raised 是否升起
     * @param height 目标高度（mm）
     */
    virtual bool controlPlatform(bool raised, double height = 0.0) = 0;
    
    /**
     * @brief 获取墨量信息
     */
    virtual double getInkLevel() const = 0;
    
    // ========== 状态监控 ==========
    
    /**
     * @brief 注册状态变化回调
     */
    virtual void registerStateCallback(StateChangeCallback callback) = 0;
    
    /**
     * @brief 开始状态监控（定期上报状态）
     */
    virtual void startMonitoring() = 0;
    
    /**
     * @brief 停止状态监控
     */
    virtual void stopMonitoring() = 0;
    
    // ========== 设备特定操作 ==========
    
    /**
     * @brief 执行自定义命令（用于扩展）
     */
    virtual bool executeCommand(const std::string& command, const std::map<std::string, std::string>& params) = 0;
    
    // ========== 多喷头支持 ==========
    
    /**
     * @brief 获取喷头列表
     * @return 喷头信息列表
     */
    virtual std::vector<PrintheadInfo> getPrintheads() const = 0;
    
    /**
     * @brief 切换喷头
     * @param printheadId 喷头ID
     * @return 是否成功
     */
    virtual bool switchPrinthead(const std::string& printheadId) = 0;
    
    /**
     * @brief 获取当前激活的喷头
     * @return 当前激活的喷头ID，如果没有则返回空字符串
     */
    virtual std::string getActivePrinthead() const = 0;
    
    /**
     * @brief 执行多喷头GCODE
     * @param gcode GCODE内容（包含喷头切换指令，如T0, T1等）
     * @return 打印future
     */
    virtual std::future<bool> executeMultiPrintheadGCode(const std::string& gcode) = 0;
};

} // namespace DeviceManager

