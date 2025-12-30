#pragma once

#include "../common/types.h"
#include <memory>
#include <map>
#include <mutex>
#include <vector>
#include <string>
#include <functional>

namespace DeviceManager {

/**
 * @brief 设备绑定管理器
 * 
 * 负责管理APP用户与设备的绑定关系：
 * 1. 设备绑定/解绑
 * 2. 用户设备列表查询
 * 3. 绑定权限管理
 * 4. 绑定状态同步
 */
class DeviceBindingManager {
public:
    DeviceBindingManager();
    ~DeviceBindingManager();
    
    /**
     * @brief 绑定设备到用户
     * @param userId 用户ID
     * @param deviceId 设备ID
     * @param deviceName 用户自定义设备名称（可选）
     * @param isOwner 是否为设备所有者
     * @return 绑定ID，失败返回空字符串
     */
    std::string bindDevice(
        const std::string& userId,
        const std::string& deviceId,
        const std::string& deviceName = "",
        bool isOwner = true
    );
    
    /**
     * @brief 解绑设备
     * @param bindingId 绑定ID
     * @return 是否成功
     */
    bool unbindDevice(const std::string& bindingId);
    
    /**
     * @brief 通过用户ID和设备ID解绑
     */
    bool unbindDevice(const std::string& userId, const std::string& deviceId);
    
    /**
     * @brief 获取用户的设备列表
     * @param userId 用户ID
     * @return 设备绑定列表
     */
    std::vector<DeviceBinding> getUserDevices(const std::string& userId) const;
    
    /**
     * @brief 获取设备的所有绑定用户
     * @param deviceId 设备ID
     * @return 用户绑定列表
     */
    std::vector<DeviceBinding> getDeviceUsers(const std::string& deviceId) const;
    
    /**
     * @brief 检查用户是否绑定设备
     */
    bool isDeviceBoundToUser(const std::string& userId, const std::string& deviceId) const;
    
    /**
     * @brief 获取绑定信息
     */
    DeviceBinding getBinding(const std::string& bindingId) const;
    
    /**
     * @brief 获取用户对设备的绑定信息
     */
    DeviceBinding getBinding(const std::string& userId, const std::string& deviceId) const;
    
    /**
     * @brief 更新设备名称
     */
    bool updateDeviceName(const std::string& bindingId, const std::string& newName);
    
    /**
     * @brief 激活/停用绑定
     */
    bool setBindingActive(const std::string& bindingId, bool active);
    
    /**
     * @brief 更新最后使用时间
     */
    void updateLastUsed(const std::string& userId, const std::string& deviceId);
    
    /**
     * @brief 注册绑定变化回调
     */
    void registerBindingChangeCallback(
        std::function<void(const DeviceBinding& binding, bool isAdded)> callback
    );
    
    /**
     * @brief 获取所有绑定
     */
    std::vector<DeviceBinding> getAllBindings() const;
    
    /**
     * @brief 清除用户的所有绑定
     */
    void clearUserBindings(const std::string& userId);
    
    /**
     * @brief 清除设备的所有绑定
     */
    void clearDeviceBindings(const std::string& deviceId);

private:
    mutable std::mutex m_bindingsMutex;
    std::map<std::string, DeviceBinding> m_bindings; // bindingId -> DeviceBinding
    
    // 索引：userId -> [bindingId]
    std::map<std::string, std::vector<std::string>> m_userBindings;
    
    // 索引：deviceId -> [bindingId]
    std::map<std::string, std::vector<std::string>> m_deviceBindings;
    
    std::function<void(const DeviceBinding&, bool)> m_bindingCallback;
    
    std::string generateBindingId();
    void notifyBindingChange(const DeviceBinding& binding, bool isAdded);
};

} // namespace DeviceManager

