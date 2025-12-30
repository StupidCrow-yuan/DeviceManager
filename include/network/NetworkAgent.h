#pragma once

#include "../common/types.h"
#include <string>
#include <functional>
#include <vector>
#include <memory>
#include <map>

namespace DeviceManager {

// 消息回调函数类型
using OnMessageFn = std::function<void(const std::string& dev_id, const std::string& json_str)>;
using OnDeviceConnectedFn = std::function<void(const std::string& dev_id, bool connected)>;
using OnSSDPMessageFn = std::function<void(const std::string& json_str)>;
using OnServerConnectedFn = std::function<void(bool connected)>;

/**
 * @brief 网络通信代理
 * 
 * 负责设备管理系统的网络通信，包括：
 * 1. MQTT通信（云服务）
 * 2. HTTP/HTTPS通信（REST API）
 * 3. SSDP通信（本地设备发现）
 * 4. WebSocket通信（实时数据）
 */
class NetworkAgent {
public:
    NetworkAgent();
    virtual ~NetworkAgent();

    // ========== 初始化和配置 ==========
    
    /**
     * @brief 初始化网络代理
     * @param logDir 日志目录
     * @return 是否成功
     */
    bool initialize(const std::string& logDir = "");
    
    /**
     * @brief 关闭网络代理
     */
    void shutdown();
    
    /**
     * @brief 设置配置目录
     */
    void setConfigDir(const std::string& configDir);
    
    /**
     * @brief 设置证书文件
     */
    void setCertFile(const std::string& folder, const std::string& filename);
    
    /**
     * @brief 设置国家代码
     */
    void setCountryCode(const std::string& countryCode);

    // ========== 连接管理 ==========
    
    /**
     * @brief 连接到云服务器
     * @return 是否成功
     */
    bool connectServer();
    
    /**
     * @brief 断开云服务器连接
     */
    void disconnectServer();
    
    /**
     * @brief 检查是否已连接到服务器
     */
    bool isServerConnected() const;
    
    /**
     * @brief 连接打印机（本地网络）
     * @param devId 设备ID
     * @param devIp 设备IP
     * @param username 用户名（可选）
     * @param password 密码（可选）
     * @param useSSL 是否使用SSL
     * @return 是否成功
     */
    bool connectPrinter(const std::string& devId, 
                       const std::string& devIp,
                       const std::string& username = "",
                       const std::string& password = "",
                       bool useSSL = true);
    
    /**
     * @brief 断开打印机连接
     */
    void disconnectPrinter();
    
    /**
     * @brief 刷新连接
     */
    void refreshConnection();

    // ========== 消息发送 ==========
    
    /**
     * @brief 发送消息到设备（MQTT）
     * @param devId 设备ID
     * @param jsonStr JSON格式的消息
     * @param qos QoS级别（0, 1, 2）
     * @param flag 标志位
     * @return 是否成功
     */
    bool sendMessage(const std::string& devId, 
                    const std::string& jsonStr,
                    int qos = 1,
                    int flag = 0);
    
    /**
     * @brief 发送消息到打印机（本地网络）
     * @param jsonStr JSON格式的消息
     * @return 是否成功
     */
    bool sendMessageToPrinter(const std::string& jsonStr);

    // ========== 订阅管理 ==========
    
    /**
     * @brief 开始订阅模块
     * @param module 模块名称
     * @return 是否成功
     */
    bool startSubscribe(const std::string& module);
    
    /**
     * @brief 停止订阅模块
     * @param module 模块名称
     * @return 是否成功
     */
    bool stopSubscribe(const std::string& module);
    
    /**
     * @brief 添加设备订阅
     * @param devList 设备ID列表
     * @return 是否成功
     */
    bool addSubscribe(const std::vector<std::string>& devList);
    
    /**
     * @brief 删除设备订阅
     * @param devList 设备ID列表
     * @return 是否成功
     */
    bool delSubscribe(const std::vector<std::string>& devList);

    // ========== 回调设置 ==========
    
    /**
     * @brief 设置消息接收回调
     */
    void setOnMessageCallback(OnMessageFn callback);
    
    /**
     * @brief 设置设备连接回调
     */
    void setOnDeviceConnectedCallback(OnDeviceConnectedFn callback);
    
    /**
     * @brief 设置SSDP消息回调
     */
    void setOnSSDPMessageCallback(OnSSDPMessageFn callback);
    
    /**
     * @brief 设置服务器连接回调
     */
    void setOnServerConnectedCallback(OnServerConnectedFn callback);

    // ========== HTTP API ==========
    
    /**
     * @brief HTTP GET请求
     * @param url URL地址
     * @param headers HTTP头
     * @param response 响应内容
     * @param httpCode HTTP状态码
     * @return 是否成功
     */
    bool httpGet(const std::string& url,
                const std::map<std::string, std::string>& headers,
                std::string& response,
                int& httpCode);
    
    /**
     * @brief HTTP POST请求
     * @param url URL地址
     * @param headers HTTP头
     * @param body 请求体
     * @param response 响应内容
     * @param httpCode HTTP状态码
     * @return 是否成功
     */
    bool httpPost(const std::string& url,
                 const std::map<std::string, std::string>& headers,
                 const std::string& body,
                 std::string& response,
                 int& httpCode);

    // ========== 多设备支持 ==========
    
    /**
     * @brief 启用多设备模式
     */
    void enableMultiMachine(bool enable = true);
    
    /**
     * @brief 检查是否启用多设备模式
     */
    bool isMultiMachineEnabled() const;

private:
    // 连接状态
    bool m_serverConnected = false;
    bool m_printerConnected = false;
    std::string m_connectedDeviceId;
    std::string m_connectedDeviceIp;
    
    // 多设备支持
    bool m_multiMachineEnabled = false;
    
    // 回调函数
    OnMessageFn m_onMessageCallback;
    OnDeviceConnectedFn m_onDeviceConnectedCallback;
    OnSSDPMessageFn m_onSSDPMessageCallback;
    OnServerConnectedFn m_onServerConnectedCallback;
    
    // 配置
    std::string m_configDir;
    std::string m_logDir;
    std::string m_countryCode;
    
    // 订阅列表
    std::vector<std::string> m_subscribedDevices;
    std::vector<std::string> m_subscribedModules;
    
    // 内部方法
    void onMessageReceived(const std::string& devId, const std::string& jsonStr);
    void onSSDPMessageReceived(const std::string& jsonStr);
    void onServerConnectionChanged(bool connected);
};

} // namespace DeviceManager

