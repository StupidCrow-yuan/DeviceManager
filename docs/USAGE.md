# 使用指南

## 编译

### 前置要求

- CMake 3.15+
- C++17 编译器（GCC 7+, Clang 5+, MSVC 2017+）
- OpenSSL 开发库

### Windows

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### Linux

```bash
mkdir build
cd build
cmake ..
make -j4
```

### macOS

```bash
mkdir build
cd build
cmake ..
make -j4
```

## 运行

### 基本运行

```bash
./device_manager
```

### 指定端口

```bash
./device_manager --port 9000 --ws-port 9001
```

### 查看帮助

```bash
./device_manager --help
```

## API使用示例

### 1. 获取设备列表

```bash
curl http://localhost:8080/api/devices
```

响应：
```json
{
  "devices": [
    {
      "deviceId": "fdm_printer_001",
      "name": "FDM Printer 001",
      "type": 0,
      "model": "FDM-3000",
      "ipAddress": "192.168.1.100",
      "macAddress": "00:11:22:33:44:55"
    }
  ]
}
```

### 2. 获取设备状态

```bash
curl "http://localhost:8080/api/device/state?deviceId=fdm_printer_001"
```

响应：
```json
{
  "status": 1,
  "errorCode": 0,
  "bedTemperature": 60.5,
  "nozzleTemperature": 210.0,
  "inkLevel": 100.0,
  "printProgress": 45.5
}
```

### 3. 连接设备

```bash
curl -X POST http://localhost:8080/api/device/connect \
  -H "Content-Type: application/json" \
  -d "fdm_printer_001"
```

### 4. 提交打印任务

```bash
curl -X POST http://localhost:8080/api/task/submit \
  -H "Content-Type: application/json" \
  -d '{
    "type": 0,
    "deviceId": "fdm_printer_001",
    "filePath": "/path/to/model.gcode",
    "fileName": "model.gcode",
    "priority": 1
  }'
```

### 5. 获取任务列表

```bash
curl http://localhost:8080/api/tasks
```

### 6. 暂停任务

```bash
curl -X POST http://localhost:8080/api/task/pause \
  -H "Content-Type: application/json" \
  -d "task_20231201120000_123_4567"
```

## WebSocket使用示例

### JavaScript客户端

```javascript
const ws = new WebSocket('ws://localhost:8081');

ws.onmessage = (event) => {
    const data = JSON.parse(event.data);
    console.log('Received:', data);
    
    switch(data.type) {
        case 'device_state':
            console.log(`Device ${data.deviceId} status: ${data.status}`);
            console.log(`Progress: ${data.printProgress}%`);
            break;
        case 'task_status':
            console.log(`Task ${data.taskId} status: ${data.status}`);
            break;
        case 'error':
            console.error(`Error on ${data.deviceId}: ${data.message}`);
            break;
    }
};

ws.onopen = () => {
    console.log('WebSocket connected');
};
```

### Python客户端

```python
import websocket
import json

def on_message(ws, message):
    data = json.loads(message)
    print(f"Received: {data}")

ws = websocket.WebSocketApp("ws://localhost:8081",
                            on_message=on_message)
ws.run_forever()
```

## 编程接口使用

### C++ 示例

```cpp
#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/DeviceDiscovery.h"

// 创建设备发现服务
auto discovery = std::make_shared<DeviceDiscovery>();
discovery->startScanning();

// 创建设备管理器
auto deviceManager = std::make_shared<DeviceManager>(discovery);
deviceManager->initialize();
deviceManager->startMonitoring();

// 获取设备
auto device = deviceManager->getDevice("fdm_printer_001");
if (device) {
    // 连接设备
    device->connect();
    
    // 开始打印
    auto future = device->startPrint("/path/to/model.gcode");
    bool success = future.get();
    
    // 监控进度
    while (device->getPrintProgress() < 100.0) {
        std::cout << "Progress: " << device->getPrintProgress() << "%" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
```

## 任务队列使用

```cpp
#include "queue/TaskQueue.h"

auto taskQueue = std::make_shared<TaskQueue>();

// 设置任务执行器
taskQueue->setTaskExecutor([](const PrintTask& task) -> bool {
    // 执行任务逻辑
    return true;
});

taskQueue->start();

// 提交任务
PrintTask task;
task.type = TaskType::FDM;
task.deviceId = "fdm_printer_001";
task.filePath = "/path/to/model.gcode";
task.fileName = "model.gcode";
task.priority = TaskPriority::Normal;

std::string taskId = taskQueue->submitTask(task);

// 暂停任务
taskQueue->pauseTask(taskId);

// 恢复任务
taskQueue->resumeTask(taskId);

// 取消任务
taskQueue->cancelTask(taskId);
```

## 混合打印使用

```cpp
#include "coordinator/HybridCoordinator.h"

auto hybridCoordinator = std::make_shared<HybridCoordinator>(
    deviceManager, taskQueue);

// 创建混合任务
PrintTask hybridTask;
hybridTask.type = TaskType::Hybrid;
hybridTask.hybridParams.fdmDeviceId = "fdm_printer_001";
hybridTask.hybridParams.uvDeviceId = "uv_printer_001";
hybridTask.hybridParams.fdmLayerCount = 10;
hybridTask.hybridParams.uvLayerCount = 10;

// 执行混合任务
hybridCoordinator->executeHybridTask(hybridTask);

// 获取状态
auto state = hybridCoordinator->getHybridTaskState(hybridTask.taskId);
std::cout << "FDM Layer: " << state.currentFdmLayer << "/" 
          << state.totalFdmLayers << std::endl;
std::cout << "UV Layer: " << state.currentUvLayer << "/" 
          << state.totalUvLayers << std::endl;
```

## 日志

日志文件保存在 `device_logs/` 目录下，文件名格式：
```
device_manager_<timestamp>.log
```

日志内容包括：
- 设备注册/注销
- 设备连接/断开
- 设备状态变化
- 任务状态更新
- 错误信息

## 故障排查

### 设备无法发现

1. 检查设备发现服务是否启动
2. 检查网络连接（对于网络设备）
3. 尝试手动添加设备

### 任务执行失败

1. 检查设备是否在线
2. 检查文件路径是否正确
3. 查看日志文件获取详细错误信息

### API无法访问

1. 检查端口是否被占用
2. 检查防火墙设置
3. 确认服务器已启动

## 性能优化建议

1. **设备数量**: 建议不超过50个设备同时管理
2. **任务队列**: 建议队列长度不超过1000
3. **历史记录**: 每个设备最多保存1000条历史记录
4. **监控频率**: 默认1秒更新一次，可根据需要调整

