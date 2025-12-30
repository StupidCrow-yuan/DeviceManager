# 实现细节说明

本文档详细说明各个模块的实现细节，帮助理解代码。

## 1. 设备抽象接口设计

### IDevice 接口

参考 Bambu Studio 的设备抽象设计，所有设备都实现统一的 `IDevice` 接口。

**设计原则**:
- 接口与实现分离
- 支持异步操作（使用 `std::future`）
- 状态变化通过回调通知

**关键设计点**:

```cpp
// 异步打印开始
std::future<bool> startPrint(const std::string& filePath);

// 状态变化回调
void registerStateCallback(StateChangeCallback callback);
```

这样设计的好处：
1. 可以支持同步和异步两种使用方式
2. 状态变化实时通知，无需轮询
3. 易于扩展新的设备类型

## 2. 虚拟设备模拟器

### 温度模拟

使用简单的PID控制模拟：
```cpp
void simulateTemperature(double& current, double target, double rate) {
    double diff = target - current;
    double change = diff * rate * 0.01; // 每100ms的变化
    current += change;
    current += m_tempNoise(m_rng) * 0.1; // 添加噪声
}
```

### 打印进度模拟

线性进度模拟：
```cpp
void simulatePrintProgress() {
    double increment = 0.1 * m_simulationSpeed; // 可调节速度
    m_printProgress = std::min(100.0, m_printProgress + increment);
}
```

### 墨量消耗模拟

UV打印时模拟墨量消耗：
```cpp
if (m_printing && m_info.type == DeviceType::UV) {
    double consumption = 0.01 * m_simulationSpeed;
    m_inkLevel = std::max(0.0, m_inkLevel - consumption);
    
    // 墨量过低触发错误
    if (m_inkLevel < 5.0) {
        simulateError(ErrorCode::MaterialEmpty);
    }
}
```

## 3. 设备发现机制

### mDNS/Bonjour 发现

当前实现为模拟，实际应使用：

**Linux (avahi)**:
```cpp
#include <avahi-client/client.h>
#include <avahi-client/lookup.h>

// 创建客户端
avahi_client_new(...);

// 开始服务发现
avahi_service_browser_new(...);
```

**macOS/Windows (Bonjour)**:
```cpp
#include <dns_sd.h>

// 开始服务发现
DNSServiceBrowse(&sdRef, 0, 0, "_printer._tcp", NULL, 
                 browse_reply, NULL);
```

### USB设备发现

当前实现为模拟，实际应使用 libusb：

```cpp
#include <libusb-1.0/libusb.h>

// 初始化
libusb_init(NULL);

// 获取设备列表
libusb_get_device_list(ctx, &devs);

// 检查设备（通过VID/PID）
libusb_get_device_descriptor(dev, &desc);
if (desc.idVendor == PRINTER_VID && desc.idProduct == PRINTER_PID) {
    // 发现打印机
}
```

## 4. 任务队列实现

### 优先级队列

使用 `std::priority_queue` 实现：

```cpp
struct TaskComparator {
    bool operator()(const PrintTask& a, const PrintTask& b) {
        // 优先级高的在前
        if (a.priority != b.priority) {
            return static_cast<int>(a.priority) < static_cast<int>(b.priority);
        }
        // 同优先级按创建时间排序
        return a.createdAt > b.createdAt;
    }
};

std::priority_queue<PrintTask, std::vector<PrintTask>, TaskComparator> queue;
```

### 重试机制

```cpp
bool shouldRetry(const PrintTask& task) {
    return task.retryCount < task.maxRetries && 
           task.status == TaskStatus::Failed;
}

void retryTask(PrintTask& task) {
    task.retryCount++;
    task.status = TaskStatus::Queued;
    // 重新加入队列
    m_deviceQueues[task.deviceId].push(task);
}
```

### 任务执行流程

```cpp
void processLoop() {
    while (m_running) {
        // 获取下一个任务
        PrintTask task = getNextTask();
        if (!task.taskId.empty()) {
            // 执行任务
            bool success = m_taskExecutor(task);
            if (success) {
                markTaskCompleted(task.taskId);
            } else {
                markTaskFailed(task.taskId, "Execution failed");
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
```

## 5. 混合打印协调

### 协调流程

```cpp
void processHybridTask(const std::string& taskId) {
    auto& state = m_hybridTasks[taskId];
    
    // 1. 检查FDM层是否完成
    if (state.fdmPrinting) {
        if (fdmDevice->getPrintProgress() >= 100.0) {
            state.fdmPrinting = false;
            state.currentFdmLayer++;
        }
    }
    
    // 2. 执行下一FDM层
    if (!state.fdmPrinting && state.currentFdmLayer < state.totalFdmLayers) {
        executeFdmLayer(state, state.currentFdmLayer);
        state.fdmPrinting = true;
    }
    
    // 3. FDM完成后执行UV层
    else if (!state.uvPrinting && !state.fdmPrinting) {
        preparePlatformForUv(state.uvDeviceId);
        executeUvLayer(state, state.currentUvLayer);
        state.uvPrinting = true;
    }
    
    // 4. UV完成后固化
    if (state.uvPrinting && uvDevice->getPrintProgress() >= 100.0) {
        activateCuringLamp(state.uvDeviceId, 100.0, 5000);
        state.uvPrinting = false;
        state.currentUvLayer++;
    }
}
```

### 平台控制

```cpp
bool preparePlatformForUv(const std::string& uvDeviceId) {
    auto device = m_deviceManager->getDevice(uvDeviceId);
    // 升起平台到合适高度（例如10mm）
    return device->controlPlatform(true, 10.0);
}
```

### 固化灯控制

```cpp
bool activateCuringLamp(const std::string& uvDeviceId, 
                        double intensity, int durationMs) {
    auto device = m_deviceManager->getDevice(uvDeviceId);
    
    // 开启固化灯
    device->controlCuringLamp(true, intensity);
    
    // 等待固化时间
    std::this_thread::sleep_for(std::chrono::milliseconds(durationMs));
    
    // 关闭固化灯
    device->controlCuringLamp(false, 0.0);
    
    return true;
}
```

## 6. REST API实现

### 路由注册

```cpp
void registerRoutes() {
    m_routes["GET /api/devices"] = [this](const HttpRequest& req) {
        return handleGetDevices(req);
    };
    // ... 更多路由
}
```

### 请求处理

```cpp
HttpResponse handleGetDevices(const HttpRequest& req) {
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
```

### HTTP服务器

当前使用原生socket实现，实际生产环境建议使用：
- [cpp-httplib](https://github.com/yhirose/cpp-httplib)
- [crow](https://github.com/ipkn/crow)
- [pistache](https://github.com/pistacheio/pistache)

## 7. WebSocket实现

### 消息格式

```json
{
  "type": "device_state",
  "deviceId": "fdm_printer_001",
  "status": 1,
  "printProgress": 45.5
}
```

### 广播机制

```cpp
void broadcast(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_clientsMutex);
    std::string frame = buildWebSocketFrame(message);
    for (int client : m_clients) {
        send(client, frame.c_str(), frame.length(), 0);
    }
}
```

**注意**: 当前WebSocket实现为简化版，实际应使用：
- [websocketpp](https://github.com/zaphoyd/websocketpp)
- [uWebSockets](https://github.com/uNetworking/uWebSockets)

## 8. 状态历史存储

### 内存存储

```cpp
std::map<std::string, std::vector<DeviceState>> m_deviceHistory;

void saveStateToHistory(const std::string& deviceId, const DeviceState& state) {
    auto& history = m_deviceHistory[deviceId];
    history.push_back(state);
    
    // 限制历史记录大小
    if (history.size() > MAX_HISTORY_SIZE) {
        history.erase(history.begin());
    }
}
```

### 扩展为数据库

可以扩展为使用SQLite或其他数据库：

```cpp
class HistoryDatabase {
    void saveState(const std::string& deviceId, const DeviceState& state);
    std::vector<DeviceState> query(const std::string& deviceId, 
                                   time_t start, time_t end);
};
```

## 9. 线程安全

### 互斥锁使用

所有共享数据都使用 `std::mutex` 保护：

```cpp
mutable std::mutex m_devicesMutex;
std::map<std::string, std::shared_ptr<IDevice>> m_devices;

std::shared_ptr<IDevice> getDevice(const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_devicesMutex);
    return m_devices[deviceId];
}
```

### 原子变量

简单状态使用原子变量：

```cpp
std::atomic<bool> m_running{false};
std::atomic<double> m_printProgress{0.0};
```

## 10. 错误处理

### 错误码定义

```cpp
enum class ErrorCode {
    None = 0,
    ConnectionFailed = 1001,
    TemperatureError = 1002,
    MaterialEmpty = 1003,
    // ...
};
```

### 错误传播

```cpp
void markTaskFailed(const std::string& taskId, const std::string& errorMessage) {
    auto& task = m_allTasks[taskId];
    task.errorMessage = errorMessage;
    task.status = TaskStatus::Failed;
    
    // 检查是否需要重试
    if (shouldRetry(task)) {
        retryTask(task);
    }
}
```

## 11. 性能考虑

### 避免频繁锁竞争

- 使用读写锁（`std::shared_mutex`）优化读多写少场景
- 减少锁持有时间
- 使用无锁数据结构（如 `std::atomic`）

### 内存管理

- 使用智能指针管理资源
- 限制历史记录大小
- 及时清理完成的任务

### 网络优化

- 使用连接池
- 批量发送WebSocket消息
- 压缩JSON响应

## 12. 扩展点

### 添加新设备类型

1. 在 `DeviceType` 枚举中添加新类型
2. 实现 `IDevice` 接口
3. 在 `DeviceManager::onDeviceDiscovered()` 中处理

### 添加新任务类型

1. 在 `TaskType` 枚举中添加新类型
2. 扩展 `PrintTask` 结构
3. 在 `TaskQueue` 中处理新类型

### 添加新的API端点

1. 在 `RestApiServer::registerRoutes()` 中添加路由
2. 实现处理函数
3. 更新API文档

