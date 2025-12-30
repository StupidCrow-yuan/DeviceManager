# 设备管理系统完整设计文档

## 概述

本文档汇总了设备管理系统的完整设计、实现和测试方案。

## 文档导航

### 核心文档

1. **[设备管理模块详解](DEVICE_MANAGER_MODULE.md)**
   - 每个模块的核心思想
   - 关键接口说明
   - 实现细节
   - 测试方法

2. **[快速开始指南](QUICK_START.md)**
   - 编译和运行
   - 模块测试步骤
   - API测试方法
   - 常见问题

3. **[测试指南](DEVICE_MANAGER_TESTING.md)**
   - 测试程序说明
   - 测试模块详解
   - 测试输出说明
   - 扩展测试方法

## 系统架构

### 模块组成

```
设备管理系统
├── 设备发现模块 (DeviceDiscovery)
│   └── 自动发现局域网设备
│
├── 设备管理模块 (DeviceManager)
│   └── 设备生命周期管理
│
├── 设备抽象层 (IDevice)
│   ├── VirtualDevice (虚拟设备)
│   └── RealDevice (真实设备，待实现)
│
├── 任务队列模块 (TaskQueue)
│   └── 任务调度和执行
│
├── 混合协调模块 (HybridCoordinator)
│   └── FDM/UV协调打印
│
└── 设备绑定模块 (DeviceBindingManager)
    └── 用户设备绑定管理
```

### 数据流

```
设备发现 → 设备注册 → 设备连接 → 状态监控
    ↓
任务提交 → 任务排队 → 任务执行 → 状态更新
    ↓
混合任务 → 协调执行 → FDM打印 → UV打印 → 完成
```

## 核心功能

### 1. 设备发现

- ✅ mDNS/Bonjour发现（模拟）
- ✅ USB设备扫描（模拟）
- ✅ 手动添加设备
- ✅ 设备超时检测

### 2. 设备管理

- ✅ 设备注册与注销
- ✅ 设备连接与断开
- ✅ 实时状态监控
- ✅ 历史状态记录

### 3. 虚拟设备

- ✅ FDM设备模拟
- ✅ UV设备模拟
- ✅ 混合设备模拟
- ✅ G-code解析
- ✅ 温度模拟
- ✅ 打印进度模拟

### 4. 任务队列

- ✅ 任务提交
- ✅ 优先级调度
- ✅ 任务暂停/恢复
- ✅ 失败重试

### 5. 混合打印协调

- ✅ FDM/UV协调
- ✅ 打印流程控制
- ✅ 状态跟踪

### 6. 设备绑定

- ✅ 用户设备绑定
- ✅ 绑定关系查询
- ✅ 绑定管理

## 测试程序

### 编译

```bash
cd build
cmake ..
cmake --build . --target test_device_manager
```

### 运行

```bash
./test_device_manager
```

### 测试菜单

1. 测试设备发现
2. 测试设备管理
3. 测试设备状态监控
4. 测试任务队列
5. 测试设备绑定
6. 测试混合打印协调
7. 测试虚拟设备功能
8. 运行所有测试
9. 显示设备列表
10. 显示任务列表

## 代码结构

```
DeviceManager/
├── include/                  # 头文件
│   ├── device/              # 设备相关
│   │   ├── IDevice.h       # 设备接口
│   │   ├── VirtualDevice.h # 虚拟设备
│   │   ├── DeviceManager.h # 设备管理器
│   │   └── VirtualGCodeParser.h # G-code解析
│   ├── discovery/           # 设备发现
│   │   ├── IDeviceDiscovery.h
│   │   └── DeviceDiscovery.h
│   ├── queue/               # 任务队列
│   │   └── TaskQueue.h
│   ├── coordinator/         # 混合协调
│   │   └── HybridCoordinator.h
│   ├── binding/             # 设备绑定
│   │   └── DeviceBindingManager.h
│   ├── api/                 # API服务
│   │   ├── RestApiServer.h
│   │   └── WebSocketServer.h
│   └── common/              # 通用类型
│       └── types.h
│
├── src/                     # 源文件
│   └── (对应include结构)
│
├── tests/                   # 测试程序
│   └── test_device_manager.cpp
│
├── docs/                    # 文档
│   ├── DEVICE_MANAGER_MODULE.md
│   ├── QUICK_START.md
│   ├── DEVICE_MANAGER_TESTING.md
│   └── DEVICE_MANAGER_COMPLETE.md (本文件)
│
└── CMakeLists.txt
```

## 使用示例

### 基本使用

```cpp
// 1. 创建设备发现服务
auto discovery = std::make_shared<DeviceDiscovery>();
discovery->startScanning();

// 2. 创建设备管理器
auto deviceManager = std::make_shared<DeviceManager>(discovery);
deviceManager->initialize();
deviceManager->startMonitoring();

// 3. 创建任务队列
auto taskQueue = std::make_shared<TaskQueue>();
taskQueue->setTaskExecutor([deviceManager](const PrintTask& task) -> bool {
    auto device = deviceManager->getDevice(task.deviceId);
    if (!device) return false;
    auto future = device->startPrint(task.filePath);
    return future.get();
});
taskQueue->start();

// 4. 提交任务
PrintTask task;
task.type = TaskType::FDM;
task.deviceId = "device_001";
task.filePath = "/path/to/model.gcode";
std::string taskId = taskQueue->submitTask(task);
```

### 混合打印

```cpp
// 创建混合协调器
auto coordinator = std::make_shared<HybridCoordinator>(deviceManager, taskQueue);

// 创建混合任务
PrintTask hybridTask;
hybridTask.type = TaskType::Hybrid;
hybridTask.printMode = PrintMode::Hybrid;
hybridTask.hybridParams.fdmDeviceId = "fdm_001";
hybridTask.hybridParams.uvDeviceId = "uv_001";
hybridTask.hybridParams.fdmLayerCount = 10;
hybridTask.hybridParams.uvLayerCount = 5;

// 执行混合任务
coordinator->executeHybridTask(hybridTask);
```

## 扩展指南

### 添加真实设备支持

1. 实现`IDevice`接口
2. 在`DeviceManager::onDeviceDiscovered()`中创建实例
3. 实现设备特定的通信协议

### 扩展设备发现

1. 实现真实的mDNS/Bonjour扫描
2. 实现USB设备扫描
3. 添加其他发现方式

### 扩展任务队列

1. 添加新的任务类型
2. 实现自定义调度算法
3. 添加任务依赖关系

## API接口

### REST API

- `GET /api/devices` - 获取设备列表
- `GET /api/device?deviceId=xxx` - 获取设备信息
- `GET /api/device/state?deviceId=xxx` - 获取设备状态
- `POST /api/task/submit` - 提交任务
- `GET /api/tasks` - 获取任务列表

### WebSocket

- 设备状态变化通知
- 任务状态变化通知

## 总结

设备管理系统提供了：

- ✅ **完整的模块设计**：每个模块职责清晰
- ✅ **虚拟设备支持**：可以独立测试，无需真实设备
- ✅ **测试程序**：交互式测试，便于验证功能
- ✅ **详细文档**：模块详解、快速开始、测试指南
- ✅ **扩展性**：易于添加新功能和设备支持

**下一步**：
1. 运行测试程序，验证各个模块
2. 阅读模块详解文档，理解设计思想
3. 根据需要扩展功能
4. 集成到主应用中

