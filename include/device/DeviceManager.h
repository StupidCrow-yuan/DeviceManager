#pragma once

#include "../common/types.h"
#include "IDevice.h"
#include "../discovery/IDeviceDiscovery.h"
#include "../network/NetworkAgent.h"
#include <memory>
#include <map>
#include <mutex>
#include <vector>
#include <functional>
#include <fstream>
#include <thread>
#include <atomic>

// 前向声明
namespace DeviceManager {
    class MachineObject;
    class DeviceManagerRefresher;
}

namespace DeviceManager {

// 前向声明
class DeviceManagerRefresher;

/**
 * @brief 设备管理器
 * 
 * 负责：
 * 1. 设备注册与管理（区分本地设备和用户设备）
 * 2. 设备状态监控与历史日志
 * 3. 设备生命周期管理
 * 4. 设备发现和订阅
 */
class DeviceManager {
    friend class DeviceManagerRefresher;
    
public:
    DeviceManager(std::shared_ptr<IDeviceDiscovery> discovery,
                  std::shared_ptr<NetworkAgent> networkAgent = nullptr);
    ~DeviceManager();
    
    /**
     * @brief 初始化设备管理器
     */
    bool initialize();
    
    /**
     * @brief 关闭设备管理器
     */
    void shutdown();
    
    // ========== 设备管理 ==========
    
    /**
     * @brief 设置网络代理
     */
    void setNetworkAgent(std::shared_ptr<NetworkAgent> agent);
    
    /**
     * @brief 获取网络代理
     */
    NetworkAgent* getNetworkAgent() const;
    
    /**
     * @brief 注册设备（兼容旧接口）
     * @param device 设备实例
     * @return 是否成功
     */
    bool registerDevice(std::shared_ptr<IDevice> device);
    
    /**
     * @brief 注册设备对象（新接口）
     * @param machineObject 设备对象
     * @return 是否成功
     */
    bool registerMachineObject(std::shared_ptr<MachineObject> machineObject);
    
    /**
     * @brief 注销设备
     */
    bool unregisterDevice(const std::string& deviceId);
    
    /**
     * @brief 获取设备（兼容旧接口）
     */
    std::shared_ptr<IDevice> getDevice(const std::string& deviceId);
    
    /**
     * @brief 获取设备对象（新接口）
     */
    std::shared_ptr<MachineObject> getMachineObject(const std::string& deviceId);
    
    /**
     * @brief 获取所有设备（兼容旧接口）
     */
    std::vector<std::shared_ptr<IDevice>> getAllDevices();
    
    /**
     * @brief 获取所有设备对象（新接口）
     */
    std::vector<std::shared_ptr<MachineObject>> getAllMachineObjects();
    
    /**
     * @brief 获取设备信息列表
     */
    std::vector<DeviceInfo> getDeviceInfoList() const;
    
    // ========== 本地设备管理（参考BambuStudio） ==========
    
    /**
     * @brief 获取本地设备
     */
    std::shared_ptr<MachineObject> getLocalMachine(const std::string& deviceId) const;
    
    /**
     * @brief 获取所有本地设备
     */
    std::map<std::string, std::shared_ptr<MachineObject>> getLocalMachineList() const;
    
    /**
     * @brief 删除本地设备
     */
    void eraseLocalMachine(const std::string& deviceId);
    
    /**
     * @brief 设置本地选中设备
     */
    void setLocalSelectedMachine(const std::string& deviceId);
    
    /**
     * @brief 获取本地选中设备
     */
    std::shared_ptr<MachineObject> getLocalSelectedMachine() const;
    
    // ========== 用户设备管理（参考BambuStudio） ==========
    
    /**
     * @brief 获取用户设备
     */
    std::shared_ptr<MachineObject> getUserMachine(const std::string& deviceId) const;
    
    /**
     * @brief 获取所有用户设备
     */
    std::map<std::string, std::shared_ptr<MachineObject>> getUserMachineList() const;
    
    /**
     * @brief 删除用户设备
     */
    void eraseUserMachine(const std::string& deviceId);
    
    /**
     * @brief 清除用户信息
     */
    void cleanUserInfo();
    
    /**
     * @brief 更新用户设备列表（从云服务）
     */
    void updateUserMachineList();
    
    // ========== 设备选择 ==========
    
    /**
     * @brief 设置选中设备
     */
    bool setSelectedMachine(const std::string& deviceId);
    
    /**
     * @brief 获取选中设备
     */
    std::shared_ptr<MachineObject> getSelectedMachine() const;
    
    /**
     * @brief 获取我的设备（本地+用户）
     */
    std::shared_ptr<MachineObject> getMyMachine(const std::string& deviceId) const;
    
    /**
     * @brief 获取我的所有设备
     */
    std::map<std::string, std::shared_ptr<MachineObject>> getMyMachineList() const;
    
    /**
     * @brief 连接设备
     */
    bool connectDevice(const std::string& deviceId);
    
    /**
     * @brief 断开设备
     */
    bool disconnectDevice(const std::string& deviceId);
    
    // ========== 设备订阅（参考BambuStudio） ==========
    
    /**
     * @brief 订阅设备列表
     */
    void subscribeDeviceList(const std::vector<std::string>& devList);
    
    /**
     * @brief 添加用户订阅
     */
    void addUserSubscribe();
    
    /**
     * @brief 删除用户订阅
     */
    void delUserSubscribe();
    
    // ========== 状态监控 ==========
    
    /**
     * @brief 获取设备当前状态
     */
    DeviceState getDeviceState(const std::string& deviceId) const;
    
    /**
     * @brief 获取所有设备状态
     */
    std::map<std::string, DeviceState> getAllDeviceStates() const;
    
    /**
     * @brief 注册状态变化回调
     */
    void registerStateChangeCallback(std::function<void(const std::string&, const DeviceState&)> callback);
    
    /**
     * @brief 开始监控所有设备
     */
    void startMonitoring();
    
    /**
     * @brief 停止监控
     */
    void stopMonitoring();
    
    /**
     * @brief 开始刷新器（参考BambuStudio）
     */
    void startRefresher();
    
    /**
     * @brief 停止刷新器
     */
    void stopRefresher();
    
    // ========== 历史日志 ==========
    
    /**
     * @brief 获取设备历史状态
     * @param deviceId 设备ID
     * @param startTime 开始时间
     * @param endTime 结束时间
     */
    std::vector<DeviceState> getDeviceHistory(
        const std::string& deviceId,
        std::chrono::system_clock::time_point startTime,
        std::chrono::system_clock::time_point endTime
    ) const;
    
    /**
     * @brief 设置日志存储路径
     */
    void setLogPath(const std::string& logPath);

    // ========== 设备发现处理（参考BambuStudio） ==========
    
    /**
     * @brief 处理设备在线消息
     */
    void onMachineAlive(const std::string& jsonStr);
    
    /**
     * @brief 插入本地设备
     */
    std::shared_ptr<MachineObject> insertLocalDevice(
        const std::string& devName,
        const std::string& devId,
        const std::string& devIp,
        const std::string& connectionType,
        const std::string& bindState,
        const std::string& version,
        const std::string& accessCode,
        const std::string& printerType);

private:
    std::shared_ptr<IDeviceDiscovery> m_discovery;
    std::shared_ptr<NetworkAgent> m_networkAgent;
    
    // 设备列表（兼容旧接口）
    mutable std::mutex m_devicesMutex;
    std::map<std::string, std::shared_ptr<IDevice>> m_devices;
    
    // 设备对象列表（新接口，参考BambuStudio）
    std::map<std::string, std::shared_ptr<MachineObject>> m_localMachineList;  // 本地设备（SSDP/mDNS发现）
    std::map<std::string, std::shared_ptr<MachineObject>> m_userMachineList;   // 用户设备（云服务）
    
    // 选中设备
    std::string m_selectedMachine;        // 当前选中设备ID
    std::string m_localSelectedMachine;   // 本地选中设备ID
    
    // 设备刷新器（参考BambuStudio）
    std::unique_ptr<DeviceManagerRefresher> m_refresher;
    
    // 状态历史存储（内存中，可扩展为数据库）
    mutable std::mutex m_historyMutex;
    std::map<std::string, std::vector<DeviceState>> m_deviceHistory;
    static constexpr size_t MAX_HISTORY_SIZE = 1000; // 每个设备最多保存1000条历史记录
    
    // 日志文件
    std::string m_logPath;
    std::ofstream m_logFile;
    std::mutex m_logMutex;
    
    // 状态变化回调
    std::function<void(const std::string&, const DeviceState&)> m_stateCallback;
    
    // 内部方法
    void onDeviceDiscovered(const DeviceInfo& deviceInfo);
    void onDeviceLost(const std::string& deviceId);
    void onDeviceStateChanged(const std::string& deviceId, const DeviceState& state);
    
    void saveStateToHistory(const std::string& deviceId, const DeviceState& state);
    void writeLog(const std::string& message);
    
    // 设备刷新相关（参考BambuStudio）
    void keepAlive();
    void checkPushing();
    void onSelectedMachineChanged(const std::string& preDevId, const std::string& newDevId);
    void onSelectedMachineLost();
};

/**
 * @brief 设备管理器刷新器
 * 
 * 参考BambuStudio的DeviceManagerRefresher设计
 * 定时刷新设备状态
 */
class DeviceManagerRefresher {
public:
    DeviceManagerRefresher(DeviceManager* manager);
    ~DeviceManagerRefresher();
    
    /**
     * @brief 开始刷新
     */
    void start();
    
    /**
     * @brief 停止刷新
     */
    void stop();
    
    /**
     * @brief 检查是否正在运行
     */
    bool isRunning() const;

private:
    DeviceManager* m_manager;
    std::atomic<bool> m_running{false};
    std::thread m_refreshThread;
    std::atomic<int> m_refreshIntervalMs{1000}; // 刷新间隔（毫秒）
    
    void refreshLoop();
};

} // namespace DeviceManager

