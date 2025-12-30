#include "network/NetworkAgent.h"
#include <iostream>
#include <sstream>
#include <algorithm>

namespace DeviceManager {

NetworkAgent::NetworkAgent() {
}

NetworkAgent::~NetworkAgent() {
    shutdown();
}

bool NetworkAgent::initialize(const std::string& logDir) {
    m_logDir = logDir;
    // TODO: 初始化MQTT、HTTP、SSDP等网络组件
    return true;
}

void NetworkAgent::shutdown() {
    disconnectServer();
    disconnectPrinter();
    // TODO: 清理网络资源
}

void NetworkAgent::setConfigDir(const std::string& configDir) {
    m_configDir = configDir;
}

void NetworkAgent::setCertFile(const std::string& folder, const std::string& filename) {
    // TODO: 设置证书文件
}

void NetworkAgent::setCountryCode(const std::string& countryCode) {
    m_countryCode = countryCode;
}

bool NetworkAgent::connectServer() {
    // TODO: 实现MQTT服务器连接
    m_serverConnected = true;
    onServerConnectionChanged(true);
    return true;
}

void NetworkAgent::disconnectServer() {
    // TODO: 断开MQTT连接
    m_serverConnected = false;
    onServerConnectionChanged(false);
}

bool NetworkAgent::isServerConnected() const {
    return m_serverConnected;
}

bool NetworkAgent::connectPrinter(const std::string& devId, 
                                 const std::string& devIp,
                                 const std::string& username,
                                 const std::string& password,
                                 bool useSSL) {
    // TODO: 实现本地打印机连接（MQTT over LAN或WebSocket）
    m_connectedDeviceId = devId;
    m_connectedDeviceIp = devIp;
    m_printerConnected = true;
    
    if (m_onDeviceConnectedCallback) {
        m_onDeviceConnectedCallback(devId, true);
    }
    return true;
}

void NetworkAgent::disconnectPrinter() {
    // TODO: 断开打印机连接
    if (m_onDeviceConnectedCallback && !m_connectedDeviceId.empty()) {
        m_onDeviceConnectedCallback(m_connectedDeviceId, false);
    }
    m_connectedDeviceId.clear();
    m_connectedDeviceIp.clear();
    m_printerConnected = false;
}

void NetworkAgent::refreshConnection() {
    // TODO: 刷新连接
}

bool NetworkAgent::sendMessage(const std::string& devId, 
                              const std::string& jsonStr,
                              int qos,
                              int flag) {
    // TODO: 实现MQTT消息发送
    std::cout << "Sending message to device " << devId << ": " << jsonStr << std::endl;
    return true;
}

bool NetworkAgent::sendMessageToPrinter(const std::string& jsonStr) {
    // TODO: 实现本地打印机消息发送
    std::cout << "Sending message to printer: " << jsonStr << std::endl;
    return true;
}

bool NetworkAgent::startSubscribe(const std::string& module) {
    // TODO: 开始订阅模块
    m_subscribedModules.push_back(module);
    return true;
}

bool NetworkAgent::stopSubscribe(const std::string& module) {
    // TODO: 停止订阅模块
    auto it = std::find(m_subscribedModules.begin(), m_subscribedModules.end(), module);
    if (it != m_subscribedModules.end()) {
        m_subscribedModules.erase(it);
    }
    return true;
}

bool NetworkAgent::addSubscribe(const std::vector<std::string>& devList) {
    // TODO: 添加设备订阅
    m_subscribedDevices.insert(m_subscribedDevices.end(), devList.begin(), devList.end());
    return true;
}

bool NetworkAgent::delSubscribe(const std::vector<std::string>& devList) {
    // TODO: 删除设备订阅
    for (const auto& devId : devList) {
        auto it = std::find(m_subscribedDevices.begin(), m_subscribedDevices.end(), devId);
        if (it != m_subscribedDevices.end()) {
            m_subscribedDevices.erase(it);
        }
    }
    return true;
}

void NetworkAgent::setOnMessageCallback(OnMessageFn callback) {
    m_onMessageCallback = callback;
}

void NetworkAgent::setOnDeviceConnectedCallback(OnDeviceConnectedFn callback) {
    m_onDeviceConnectedCallback = callback;
}

void NetworkAgent::setOnSSDPMessageCallback(OnSSDPMessageFn callback) {
    m_onSSDPMessageCallback = callback;
}

void NetworkAgent::setOnServerConnectedCallback(OnServerConnectedFn callback) {
    m_onServerConnectedCallback = callback;
}

bool NetworkAgent::httpGet(const std::string& url,
                           const std::map<std::string, std::string>& headers,
                           std::string& response,
                           int& httpCode) {
    // TODO: 实现HTTP GET请求（使用libcurl或其他HTTP库）
    httpCode = 200;
    response = "{}";
    return true;
}

bool NetworkAgent::httpPost(const std::string& url,
                            const std::map<std::string, std::string>& headers,
                            const std::string& body,
                            std::string& response,
                            int& httpCode) {
    // TODO: 实现HTTP POST请求（使用libcurl或其他HTTP库）
    httpCode = 200;
    response = "{}";
    return true;
}

void NetworkAgent::enableMultiMachine(bool enable) {
    m_multiMachineEnabled = enable;
}

bool NetworkAgent::isMultiMachineEnabled() const {
    return m_multiMachineEnabled;
}

void NetworkAgent::onMessageReceived(const std::string& devId, const std::string& jsonStr) {
    if (m_onMessageCallback) {
        m_onMessageCallback(devId, jsonStr);
    }
}

void NetworkAgent::onSSDPMessageReceived(const std::string& jsonStr) {
    if (m_onSSDPMessageCallback) {
        m_onSSDPMessageCallback(jsonStr);
    }
}

void NetworkAgent::onServerConnectionChanged(bool connected) {
    if (m_onServerConnectedCallback) {
        m_onServerConnectedCallback(connected);
    }
}

} // namespace DeviceManager

