#include "api/RestApiServer.h"
#include "device/DeviceManager.h"
#include "coordinator/HybridCoordinator.h"
#include <sstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <ctime>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

namespace DeviceManager {

RestApiServer::RestApiServer(
    std::shared_ptr<DeviceManager> deviceManager,
    std::shared_ptr<TaskQueue> taskQueue,
    std::shared_ptr<HybridCoordinator> hybridCoordinator,
    std::shared_ptr<DeviceBindingManager> bindingManager)
    : m_deviceManager(deviceManager)
    , m_taskQueue(taskQueue)
    , m_hybridCoordinator(hybridCoordinator)
    , m_bindingManager(bindingManager)
{
    registerRoutes();
}

RestApiServer::~RestApiServer() {
    stop();
}

bool RestApiServer::start(int port) {
    if (m_running) {
        return false;
    }
    
    m_port = port;
    m_running = true;
    m_serverThread = std::thread(&RestApiServer::serverLoop, this);
    
    std::cout << "REST API Server started on port " << port << std::endl;
    return true;
}

void RestApiServer::stop() {
    if (!m_running) {
        return;
    }
    
    m_running = false;
    if (m_serverThread.joinable()) {
        m_serverThread.join();
    }
}

bool RestApiServer::isRunning() const {
    return m_running;
}

void RestApiServer::registerRoutes() {
    m_routes["GET /api/devices"] = [this](const HttpRequest& req) {
        return handleGetDevices(req);
    };
    
    m_routes["GET /api/device"] = [this](const HttpRequest& req) {
        return handleGetDevice(req);
    };
    
    m_routes["GET /api/device/state"] = [this](const HttpRequest& req) {
        return handleGetDeviceState(req);
    };
    
    m_routes["POST /api/device/connect"] = [this](const HttpRequest& req) {
        return handleConnectDevice(req);
    };
    
    m_routes["POST /api/device/disconnect"] = [this](const HttpRequest& req) {
        return handleDisconnectDevice(req);
    };
    
    m_routes["GET /api/tasks"] = [this](const HttpRequest& req) {
        return handleGetTasks(req);
    };
    
    m_routes["GET /api/task"] = [this](const HttpRequest& req) {
        return handleGetTask(req);
    };
    
    m_routes["POST /api/task/submit"] = [this](const HttpRequest& req) {
        return handleSubmitTask(req);
    };
    
    m_routes["POST /api/task/pause"] = [this](const HttpRequest& req) {
        return handlePauseTask(req);
    };
    
    m_routes["POST /api/task/resume"] = [this](const HttpRequest& req) {
        return handleResumeTask(req);
    };
    
    m_routes["POST /api/task/cancel"] = [this](const HttpRequest& req) {
        return handleCancelTask(req);
    };
    
    m_routes["GET /api/hybrid/task"] = [this](const HttpRequest& req) {
        return handleGetHybridTaskState(req);
    };
    
    m_routes["POST /api/device/bind"] = [this](const HttpRequest& req) {
        return handleBindDevice(req);
    };
    
    m_routes["POST /api/device/unbind"] = [this](const HttpRequest& req) {
        return handleUnbindDevice(req);
    };
    
    m_routes["GET /api/user/devices"] = [this](const HttpRequest& req) {
        return handleGetUserDevices(req);
    };
    
    m_routes["GET /api/device/users"] = [this](const HttpRequest& req) {
        return handleGetDeviceUsers(req);
    };
}

HttpResponse RestApiServer::handleGetDevices(const HttpRequest& req) {
    auto devices = m_deviceManager->getDeviceInfoList();
    
    std::stringstream json;
    json << "{\"devices\":[";
    for (size_t i = 0; i < devices.size(); ++i) {
        if (i > 0) json << ",";
        json << jsonEncodeDeviceInfo(devices[i]);
    }
    json << "]}";
    
    HttpResponse res;
    res.body = json.str();
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetDevice(const HttpRequest& req) {
    // 从查询参数获取deviceId
    auto pos = req.path.find("?deviceId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing deviceId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string deviceId = req.path.substr(pos + 10);
    auto device = m_deviceManager->getDevice(deviceId);
    
    if (!device) {
        HttpResponse res;
        res.statusCode = 404;
        res.body = jsonEncodeError("Device not found");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    HttpResponse res;
    res.body = jsonEncodeDeviceInfo(device->getInfo());
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetDeviceState(const HttpRequest& req) {
    auto pos = req.path.find("?deviceId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing deviceId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string deviceId = req.path.substr(pos + 10);
    auto state = m_deviceManager->getDeviceState(deviceId);
    
    HttpResponse res;
    res.body = jsonEncodeDeviceState(state);
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleConnectDevice(const HttpRequest& req) {
    // 简化：从body中解析deviceId
    std::string deviceId = req.body; // 简化处理
    
    bool success = m_deviceManager->connectDevice(deviceId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Device connected");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to connect device");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleDisconnectDevice(const HttpRequest& req) {
    std::string deviceId = req.body;
    
    bool success = m_deviceManager->disconnectDevice(deviceId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Device disconnected");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to disconnect device");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetTasks(const HttpRequest& req) {
    auto tasks = m_taskQueue->getAllTasks();
    
    std::stringstream json;
    json << "{\"tasks\":[";
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (i > 0) json << ",";
        json << jsonEncodeTask(tasks[i]);
    }
    json << "]}";
    
    HttpResponse res;
    res.body = json.str();
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetTask(const HttpRequest& req) {
    auto pos = req.path.find("?taskId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing taskId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string taskId = req.path.substr(pos + 8);
    auto task = m_taskQueue->getTask(taskId);
    
    if (task.taskId.empty()) {
        HttpResponse res;
        res.statusCode = 404;
        res.body = jsonEncodeError("Task not found");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    HttpResponse res;
    res.body = jsonEncodeTask(task);
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleSubmitTask(const HttpRequest& req) {
    // 简化：实际应该解析JSON body
    // 这里返回成功响应
    HttpResponse res;
    res.body = jsonEncodeSuccess("Task submitted");
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handlePauseTask(const HttpRequest& req) {
    std::string taskId = req.body;
    bool success = m_taskQueue->pauseTask(taskId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Task paused");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to pause task");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleResumeTask(const HttpRequest& req) {
    std::string taskId = req.body;
    bool success = m_taskQueue->resumeTask(taskId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Task resumed");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to resume task");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleCancelTask(const HttpRequest& req) {
    std::string taskId = req.body;
    bool success = m_taskQueue->cancelTask(taskId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Task cancelled");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to cancel task");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetHybridTaskState(const HttpRequest& req) {
    auto pos = req.path.find("?taskId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing taskId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string taskId = req.path.substr(pos + 8);
    auto state = m_hybridCoordinator->getHybridTaskState(taskId);
    
    if (state.taskId.empty()) {
        HttpResponse res;
        res.statusCode = 404;
        res.body = jsonEncodeError("Hybrid task not found");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::stringstream json;
    json << "{\"taskId\":\"" << state.taskId << "\","
         << "\"currentFdmLayer\":" << state.currentFdmLayer << ","
         << "\"currentUvLayer\":" << state.currentUvLayer << ","
         << "\"totalFdmLayers\":" << state.totalFdmLayers << ","
         << "\"totalUvLayers\":" << state.totalUvLayers << ","
         << "\"fdmPrinting\":" << (state.fdmPrinting ? "true" : "false") << ","
         << "\"uvPrinting\":" << (state.uvPrinting ? "true" : "false") << "}";
    
    HttpResponse res;
    res.body = json.str();
    res.headers["Content-Type"] = "application/json";
    return res;
}

std::string RestApiServer::jsonEncodeDeviceInfo(const DeviceInfo& info) {
    std::stringstream json;
    json << "{\"deviceId\":\"" << info.deviceId << "\","
         << "\"name\":\"" << info.name << "\","
         << "\"type\":" << static_cast<int>(info.type) << ","
         << "\"model\":\"" << info.model << "\","
         << "\"ipAddress\":\"" << info.ipAddress << "\","
         << "\"macAddress\":\"" << info.macAddress << "\"}";
    return json.str();
}

std::string RestApiServer::jsonEncodeDeviceState(const DeviceState& state) {
    std::stringstream json;
    json << "{\"status\":" << static_cast<int>(state.status) << ","
         << "\"errorCode\":" << static_cast<int>(state.errorCode) << ","
         << "\"bedTemperature\":" << state.bedTemperature << ","
         << "\"nozzleTemperature\":" << state.nozzleTemperature << ","
         << "\"inkLevel\":" << state.inkLevel << ","
         << "\"printProgress\":" << state.printProgress << "}";
    return json.str();
}

std::string RestApiServer::jsonEncodeTask(const PrintTask& task) {
    std::stringstream json;
    json << "{\"taskId\":\"" << task.taskId << "\","
         << "\"type\":" << static_cast<int>(task.type) << ","
         << "\"status\":" << static_cast<int>(task.status) << ","
         << "\"priority\":" << static_cast<int>(task.priority) << ","
         << "\"deviceId\":\"" << task.deviceId << "\","
         << "\"fileName\":\"" << task.fileName << "\","
         << "\"printProgress\":" << 0.0 << "}";
    return json.str();
}

std::string RestApiServer::jsonEncodeError(const std::string& message) {
    return "{\"error\":\"" + message + "\"}";
}

std::string RestApiServer::jsonEncodeSuccess(const std::string& message) {
    return "{\"success\":true,\"message\":\"" + message + "\"}";
}

void RestApiServer::serverLoop() {
    // 简化的HTTP服务器实现
    // 实际应该使用专业的HTTP库如cpp-httplib、crow等
    
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
    
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return;
    }
    
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(m_port);
    
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind socket" << std::endl;
        return;
    }
    
    if (listen(serverSocket, 10) < 0) {
        std::cerr << "Failed to listen" << std::endl;
        return;
    }
    
    std::cout << "REST API Server listening on port " << m_port << std::endl;
    
    while (m_running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
        
        if (clientSocket < 0) {
            continue;
        }
        
        // 简化：单线程处理（实际应该使用线程池）
        char buffer[4096];
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            
            HttpRequest req = parseRequest(std::string(buffer));
            std::string routeKey = req.method + " " + req.path;
            
            HttpResponse res;
            auto it = m_routes.find(routeKey);
            if (it != m_routes.end()) {
                res = it->second(req);
            } else {
                res.statusCode = 404;
                res.body = jsonEncodeError("Not found");
            }
            
            std::string response = buildResponse(res);
            send(clientSocket, response.c_str(), response.length(), 0);
        }
        
#ifdef _WIN32
        closesocket(clientSocket);
#else
        close(clientSocket);
#endif
    }
    
#ifdef _WIN32
    closesocket(serverSocket);
    WSACleanup();
#else
    close(serverSocket);
#endif
}

RestApiServer::HttpRequest RestApiServer::parseRequest(const std::string& rawRequest) {
    HttpRequest req;
    
    std::istringstream iss(rawRequest);
    std::string line;
    
    // 解析第一行（方法、路径、协议）
    if (std::getline(iss, line)) {
        std::istringstream firstLine(line);
        firstLine >> req.method >> req.path;
    }
    
    // 解析头部
    while (std::getline(iss, line) && line != "\r" && !line.empty()) {
        auto pos = line.find(':');
        if (pos != std::string::npos) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            // 去除前后空格
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);
            req.headers[key] = value;
        }
    }
    
    // 解析body
    std::getline(iss, req.body, '\0');
    
    return req;
}

HttpResponse RestApiServer::handleBindDevice(const HttpRequest& req) {
    // 简化：从body解析JSON（实际应使用JSON库）
    // 格式: {"userId":"xxx","deviceId":"xxx","deviceName":"xxx"}
    std::string userId = "user_001"; // 简化处理
    std::string deviceId = "device_001"; // 简化处理
    std::string deviceName = "My Device"; // 简化处理
    
    std::string bindingId = m_bindingManager->bindDevice(userId, deviceId, deviceName);
    
    HttpResponse res;
    if (!bindingId.empty()) {
        std::stringstream json;
        json << "{\"success\":true,\"bindingId\":\"" << bindingId << "\"}";
        res.body = json.str();
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to bind device");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleUnbindDevice(const HttpRequest& req) {
    std::string bindingId = req.body; // 简化处理
    
    bool success = m_bindingManager->unbindDevice(bindingId);
    
    HttpResponse res;
    if (success) {
        res.body = jsonEncodeSuccess("Device unbound");
    } else {
        res.statusCode = 500;
        res.body = jsonEncodeError("Failed to unbind device");
    }
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetUserDevices(const HttpRequest& req) {
    auto pos = req.path.find("?userId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing userId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string userId = req.path.substr(pos + 8);
    auto bindings = m_bindingManager->getUserDevices(userId);
    
    std::stringstream json;
    json << "{\"devices\":[";
    for (size_t i = 0; i < bindings.size(); ++i) {
        if (i > 0) json << ",";
        json << "{\"bindingId\":\"" << bindings[i].bindingId << "\","
             << "\"deviceId\":\"" << bindings[i].deviceId << "\","
             << "\"deviceName\":\"" << bindings[i].deviceName << "\","
             << "\"isOwner\":" << (bindings[i].isOwner ? "true" : "false") << "}";
    }
    json << "]}";
    
    HttpResponse res;
    res.body = json.str();
    res.headers["Content-Type"] = "application/json";
    return res;
}

HttpResponse RestApiServer::handleGetDeviceUsers(const HttpRequest& req) {
    auto pos = req.path.find("?deviceId=");
    if (pos == std::string::npos) {
        HttpResponse res;
        res.statusCode = 400;
        res.body = jsonEncodeError("Missing deviceId parameter");
        res.headers["Content-Type"] = "application/json";
        return res;
    }
    
    std::string deviceId = req.path.substr(pos + 10);
    auto bindings = m_bindingManager->getDeviceUsers(deviceId);
    
    std::stringstream json;
    json << "{\"users\":[";
    for (size_t i = 0; i < bindings.size(); ++i) {
        if (i > 0) json << ",";
        json << "{\"userId\":\"" << bindings[i].userId << "\","
             << "\"bindingId\":\"" << bindings[i].bindingId << "\","
             << "\"isOwner\":" << (bindings[i].isOwner ? "true" : "false") << "}";
    }
    json << "]}";
    
    HttpResponse res;
    res.body = json.str();
    res.headers["Content-Type"] = "application/json";
    return res;
}

std::string RestApiServer::buildResponse(const HttpResponse& response) {
    std::stringstream ss;
    ss << "HTTP/1.1 " << response.statusCode << " OK\r\n";
    
    for (const auto& header : response.headers) {
        ss << header.first << ": " << header.second << "\r\n";
    }
    
    ss << "Content-Length: " << response.body.length() << "\r\n";
    ss << "\r\n";
    ss << response.body;
    
    return ss.str();
}

} // namespace DeviceManager

