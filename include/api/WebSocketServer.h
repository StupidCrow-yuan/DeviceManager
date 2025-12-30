#pragma once

#include "../common/types.h"
#include <functional>
#include <memory>
#include <thread>
#include <atomic>
#include <set>
#include <mutex>
#include <string>

namespace DeviceManager {

/**
 * @brief WebSocket 通知服务器
 * 
 * 用于推送实时通知：
 * - 设备状态变化
 * - 任务状态更新
 * - 打印完成/错误通知
 */
class WebSocketServer {
public:
    WebSocketServer();
    ~WebSocketServer();
    
    /**
     * @brief 启动WebSocket服务器
     * @param port 端口号
     */
    bool start(int port = 8081);
    
    /**
     * @brief 停止服务器
     */
    void stop();
    
    /**
     * @brief 广播消息给所有客户端
     */
    void broadcast(const std::string& message);
    
    /**
     * @brief 发送设备状态通知
     */
    void notifyDeviceState(const std::string& deviceId, const DeviceState& state);
    
    /**
     * @brief 发送任务状态通知
     */
    void notifyTaskStatus(const PrintTask& task);
    
    /**
     * @brief 发送错误通知
     */
    void notifyError(const std::string& deviceId, const std::string& errorMessage);

private:
    std::atomic<bool> m_running{false};
    int m_port = 8081;
    
    // 客户端连接管理（简化实现）
    struct ClientConnection {
        int socket;
        std::thread thread;
    };
    
    std::mutex m_clientsMutex;
    std::set<int> m_clients;
    
    std::thread m_serverThread;
    
    void serverLoop();
    void handleClient(int clientSocket);
    
    // WebSocket协议处理（简化实现）
    std::string generateWebSocketKey();
    std::string buildWebSocketFrame(const std::string& message);
    std::string parseWebSocketFrame(const std::string& frame);
};

} // namespace DeviceManager

