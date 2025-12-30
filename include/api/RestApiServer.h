#pragma once

#include "../common/types.h"
#include "../device/DeviceManager.h"
#include "../queue/TaskQueue.h"
#include "../coordinator/HybridCoordinator.h"
#include "../binding/DeviceBindingManager.h"
#include <string>
#include <functional>
#include <map>
#include <memory>
#include <thread>
#include <atomic>

namespace DeviceManager {

/**
 * @brief REST API 服务器
 * 
 * 提供HTTP REST接口供外部调用
 * 使用简单的HTTP服务器实现（可替换为更完善的库如cpp-httplib）
 */
class RestApiServer {
public:
    RestApiServer(
        std::shared_ptr<DeviceManager> deviceManager,
        std::shared_ptr<TaskQueue> taskQueue,
        std::shared_ptr<HybridCoordinator> hybridCoordinator,
        std::shared_ptr<DeviceBindingManager> bindingManager
    );
    ~RestApiServer();
    
    /**
     * @brief 启动服务器
     * @param port 端口号
     * @return 是否成功
     */
    bool start(int port = 8080);
    
    /**
     * @brief 停止服务器
     */
    void stop();
    
    /**
     * @brief 是否运行中
     */
    bool isRunning() const;

private:
    std::shared_ptr<DeviceManager> m_deviceManager;
    std::shared_ptr<TaskQueue> m_taskQueue;
    std::shared_ptr<HybridCoordinator> m_hybridCoordinator;
    std::shared_ptr<DeviceBindingManager> m_bindingManager;
    
    std::atomic<bool> m_running{false};
    int m_port = 8080;
    
    // HTTP请求处理
    struct HttpRequest {
        std::string method;
        std::string path;
        std::map<std::string, std::string> headers;
        std::string body;
    };
    
    struct HttpResponse {
        int statusCode = 200;
        std::map<std::string, std::string> headers;
        std::string body;
    };
    
    // 路由处理函数
    using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;
    std::map<std::string, RouteHandler> m_routes;
    
    // 注册路由
    void registerRoutes();
    
    // API端点处理
    HttpResponse handleGetDevices(const HttpRequest& req);
    HttpResponse handleGetDevice(const HttpRequest& req);
    HttpResponse handleGetDeviceState(const HttpRequest& req);
    HttpResponse handleConnectDevice(const HttpRequest& req);
    HttpResponse handleDisconnectDevice(const HttpRequest& req);
    HttpResponse handleGetTasks(const HttpRequest& req);
    HttpResponse handleGetTask(const HttpRequest& req);
    HttpResponse handleSubmitTask(const HttpRequest& req);
    HttpResponse handlePauseTask(const HttpRequest& req);
    HttpResponse handleResumeTask(const HttpRequest& req);
    HttpResponse handleCancelTask(const HttpRequest& req);
    HttpResponse handleGetHybridTaskState(const HttpRequest& req);
    HttpResponse handleBindDevice(const HttpRequest& req);
    HttpResponse handleUnbindDevice(const HttpRequest& req);
    HttpResponse handleGetUserDevices(const HttpRequest& req);
    HttpResponse handleGetDeviceUsers(const HttpRequest& req);
    
    // 工具方法
    std::string jsonEncodeDeviceInfo(const DeviceInfo& info);
    std::string jsonEncodeDeviceState(const DeviceState& state);
    std::string jsonEncodeTask(const PrintTask& task);
    std::string jsonEncodeError(const std::string& message);
    std::string jsonEncodeSuccess(const std::string& message = "OK");
    
    // 简单的HTTP服务器实现（实际应该使用专业库）
    void serverLoop();
    std::thread m_serverThread;
    
    // 解析HTTP请求（简化实现）
    HttpRequest parseRequest(const std::string& rawRequest);
    std::string buildResponse(const HttpResponse& response);
};

} // namespace DeviceManager

