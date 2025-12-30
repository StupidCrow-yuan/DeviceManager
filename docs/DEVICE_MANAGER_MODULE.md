# 设备管理系统模块详解

## 模块概述

设备管理系统是核心模块，负责：
1. 设备发现与注册
2. 设备状态监控
3. 任务队列管理
4. 混合打印协调（**已完整实现FDM和UV设备处理**）
5. 设备绑定管理

**重要说明**：混合打印协调模块已经完整实现了FDM（3D打印）设备和UV设备的处理逻辑：

- **FDM设备处理**：
  - ✅ 设备状态检查（在线/离线/错误）
  - ✅ 设备连接管理
  - ✅ 温度预热控制（热床/喷嘴温度）
  - ✅ 打印任务执行
  - ✅ 打印进度监控

- **UV设备处理**：
  - ✅ 设备状态检查（在线/离线/错误）
  - ✅ 设备连接管理
  - ✅ 墨量检查（总墨量和各颜色墨量）
  - ✅ 平台准备（升起/降下，位置验证）
  - ✅ 打印任务执行
  - ✅ 固化灯控制（开启/关闭，强度调节）

## 模块架构

```
设备管理系统
├── 设备发现模块 (DeviceDiscovery)
│   ├── mDNS/Bonjour发现
│   ├── USB设备扫描
│   └── 手动添加设备
│
├── 设备管理模块 (DeviceManager)
│   ├── 设备注册与注销
│   ├── 设备状态监控
│   └── 历史状态记录
│
├── 设备抽象层 (IDevice)
│   ├── 设备接口定义
│   └── 虚拟设备实现
│
├── 任务队列模块 (TaskQueue)
│   ├── 任务排队
│   ├── 优先级调度
│   └── 失败重试
│
├── 混合协调模块 (HybridCoordinator)
│   ├── FDM/UV协调
│   └── 打印流程控制
│
└── 设备绑定模块 (DeviceBindingManager)
    ├── 用户设备绑定
    └── 绑定关系管理
```

## 核心模块详解

### 1. 设备发现模块 (DeviceDiscovery)

#### 核心思想

**职责**：自动发现局域网内的打印机设备

**设计模式**：
- 观察者模式：设备发现后通知注册的回调
- 策略模式：支持多种发现方式（mDNS/USB/手动）

#### 关键接口

```cpp
class IDeviceDiscovery {
    // 开始扫描
    void startScanning();
    
    // 停止扫描
    void stopScanning();
    
    // 注册发现回调
    void registerDiscoveredCallback(DeviceDiscoveredCallback callback);
    
    // 手动添加设备
    bool addDeviceManually(const DeviceInfo& info);
    
    // 获取已发现的设备
    std::vector<DeviceInfo> getDiscoveredDevices() const;
};
```

#### 实现细节

**扫描机制**：
- 定期扫描（默认5秒间隔）
- 设备超时检测（30秒未响应视为离线）
- 支持多种发现方式

**设备信息**：
- 设备ID（唯一标识）
- 设备类型（FDM/UV/Hybrid）
- 网络信息（IP/MAC）
- 设备信息（型号/固件版本）

#### 测试方法

```cpp
// 创建发现服务
auto discovery = std::make_shared<DeviceDiscovery>();
discovery->startScanning();

// 添加虚拟设备
DeviceInfo device;
device.deviceId = "test_device_001";
device.type = DeviceType::FDM;
discovery->addVirtualDevice(device);

// 获取发现的设备
auto devices = discovery->getDiscoveredDevices();
```

### 2. 设备管理模块 (DeviceManager)

#### 核心思想

**职责**：管理设备的生命周期和状态

**设计模式**：
- 工厂模式：根据设备信息创建设备实例
- 观察者模式：设备状态变化通知
- 单例模式：全局设备管理器

#### 关键接口

```cpp
class DeviceManager {
    // 设备注册
    bool registerDevice(std::shared_ptr<IDevice> device);
    
    // 设备连接
    bool connectDevice(const std::string& deviceId);
    
    // 获取设备状态
    DeviceState getDeviceState(const std::string& deviceId) const;
    
    // 状态监控
    void startMonitoring();
    void registerStateChangeCallback(Callback callback);
    
    // 历史记录
    std::vector<DeviceState> getDeviceHistory(...) const;
};
```

#### 实现细节

**设备注册流程**：
```
设备发现 → 创建设备实例 → 注册到管理器 → 自动连接 → 开始监控
```

**状态监控**：
- 每个设备独立监控线程
- 定期上报状态（1秒间隔）
- 状态变化触发回调
- 自动保存历史记录

**历史记录**：
- 内存存储（每个设备最多1000条）
- 可扩展为数据库存储
- 支持时间范围查询

#### 测试方法

```cpp
// 创建设备管理器
auto deviceManager = std::make_shared<DeviceManager>(discovery);
deviceManager->initialize();
deviceManager->startMonitoring();

// 连接设备
deviceManager->connectDevice("test_device_001");

// 获取状态
auto state = deviceManager->getDeviceState("test_device_001");

// 注册状态回调
deviceManager->registerStateChangeCallback(
    [](const std::string& deviceId, const DeviceState& state) {
        std::cout << "设备状态变化: " << deviceId << std::endl;
    }
);
```

### 3. 设备抽象层 (IDevice)

#### 核心思想

**职责**：定义统一的设备接口

**设计模式**：
- 接口隔离原则：清晰的接口定义
- 策略模式：不同设备类型实现不同策略

#### 关键接口

```cpp
class IDevice {
    // 连接管理
    bool connect();
    void disconnect();
    
    // 打印控制
    std::future<bool> startPrint(const std::string& filePath);
    bool pausePrint();
    bool resumePrint();
    bool cancelPrint();
    
    // 温度控制（FDM）
    bool setBedTemperature(double temperature);
    bool setNozzleTemperature(double temperature);
    
    // UV控制
    bool controlCuringLamp(bool on, double intensity);
    bool controlPlatform(bool raised, double height);
    
    // 状态获取
    DeviceState getState() const;
};
```

#### 虚拟设备实现

**VirtualDevice**：用于测试和演示

**模拟功能**：
- 温度模拟（PID控制）
- 打印进度模拟（基于G-code）
- 墨量消耗模拟
- 错误模拟

**G-code解析**：
- 解析G-code文件
- 提取打印参数
- 估算打印时间

#### 测试方法

```cpp
// 创建虚拟设备
DeviceInfo info;
info.deviceId = "virtual_fdm_001";
info.type = DeviceType::FDM;
auto device = std::make_shared<VirtualDevice>(info);

// 连接设备
device->connect();

// 设置温度
device->setBedTemperature(60.0);
device->setNozzleTemperature(210.0);

// 开始打印
auto future = device->startPrint("/path/to/model.gcode");
bool success = future.get();

// 监控进度
while (device->getPrintProgress() < 100.0) {
    std::cout << "进度: " << device->getPrintProgress() << "%" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));
}
```

### 4. 任务队列模块 (TaskQueue)

#### 核心思想

**职责**：管理打印任务的排队和执行

**设计模式**：
- 优先级队列：按优先级调度
- 策略模式：任务执行器可配置
- 观察者模式：任务状态变化通知

#### 关键接口

```cpp
class TaskQueue {
    // 提交任务
    std::string submitTask(const PrintTask& task);
    
    // 任务控制
    bool pauseTask(const std::string& taskId);
    bool resumeTask(const std::string& taskId);
    bool cancelTask(const std::string& taskId);
    
    // 获取任务
    PrintTask getTask(const std::string& taskId) const;
    std::vector<PrintTask> getAllTasks() const;
    
    // 设置执行器
    void setTaskExecutor(TaskExecutor executor);
    
    // 启动/停止
    void start();
    void stop();
};
```

#### 实现细节

**优先级队列**：
- 使用`std::priority_queue`
- 优先级高的任务先执行
- 同优先级按创建时间排序

**任务状态流转**：
```
Pending → Queued → Running → Completed
                    ↓
                  Paused
                    ↓
                  Failed → (Retry) → Queued
```

**重试机制**：
- 失败任务自动重试
- 可配置最大重试次数
- 重试后重新加入队列

#### 测试方法

```cpp
// 创建任务队列
auto taskQueue = std::make_shared<TaskQueue>();

// 设置执行器
taskQueue->setTaskExecutor([](const PrintTask& task) -> bool {
    // 执行任务逻辑
    return true;
});

taskQueue->start();

// 提交任务
PrintTask task;
task.type = TaskType::FDM;
task.deviceId = "test_device_001";
task.filePath = "/path/to/model.gcode";
task.priority = TaskPriority::Normal;

std::string taskId = taskQueue->submitTask(task);

// 暂停任务
taskQueue->pauseTask(taskId);

// 恢复任务
taskQueue->resumeTask(taskId);
```

### 5. 混合打印协调模块 (HybridCoordinator)

#### 核心思想

**职责**：协调FDM和UV打印机的混合打印任务

**设计模式**：
- 状态机模式：管理混合打印状态
- 协调者模式：协调多个设备

#### 关键接口

```cpp
class HybridCoordinator {
    // 执行混合任务
    bool executeHybridTask(const PrintTask& task);
    
    // 获取混合任务状态
    HybridTaskState getHybridTaskState(const std::string& taskId) const;
    
    // 任务控制
    bool pauseHybridTask(const std::string& taskId);
    bool resumeHybridTask(const std::string& taskId);
    bool cancelHybridTask(const std::string& taskId);
};
```

#### 实现细节

**混合打印流程**：
```
1. FDM打印全部层（支架/底座）
   ├─ 检查FDM设备状态
   ├─ FDM设备预热（温度控制）
   ├─ 开始FDM打印
   └─ 等待FDM完成
2. 等待FDM完成
3. 准备UV平台
   ├─ 检查UV设备状态
   ├─ 检查UV墨量
   └─ 升起平台到合适高度
4. UV打印（表面喷墨）
   ├─ 开始UV打印
   ├─ 等待UV打印完成
   └─ 激活固化灯
5. 固化
   ├─ 开启固化灯
   ├─ 等待固化时间
   └─ 关闭固化灯
6. 完成
```

**FDM设备处理**：
- ✅ 设备状态检查（在线/离线/错误）
- ✅ 设备连接管理
- ✅ 温度预热控制（热床/喷嘴）
- ✅ 打印任务执行
- ✅ 打印进度监控

**UV设备处理**：
- ✅ 设备状态检查（在线/离线/错误）
- ✅ 设备连接管理
- ✅ 墨量检查（总墨量和各颜色墨量）
- ✅ 平台准备（升起/降下）
- ✅ 打印任务执行
- ✅ 固化灯控制（开启/关闭/强度调节）

**状态管理**：
- 跟踪FDM和UV的当前层
- 管理打印状态（FDM打印中/UV打印中）
- 协调两个设备的操作
- 错误处理和恢复

**错误处理**：
- 设备离线检测
- 温度预热超时
- 墨量不足检测
- 平台准备超时
- 打印超时检测

#### 测试方法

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

// 监控状态
auto state = coordinator->getHybridTaskState(hybridTask.taskId);
```

#### FDM设备处理详情

**温度控制**：
- 检查当前温度是否达到目标温度
- 如果未达到，设置目标温度并等待预热
- 预热超时检测（最多2分钟）

**打印执行**：
- 验证设备状态
- 确保设备已连接
- 启动打印任务
- 监控打印进度

#### UV设备处理详情

**墨量检查**：
- 检查总墨量（阈值：10%）
- 检查各颜色墨量（CMYK）
- 如果墨量不足，拒绝打印并报告错误

**平台控制**：
- 升起平台到指定高度（默认10mm）
- 等待平台到位（最多5秒）
- 验证平台位置

**固化灯控制**：
- 开启固化灯并设置强度
- 验证固化灯已开启
- 等待固化时间
- 关闭固化灯

### 6. 设备绑定模块 (DeviceBindingManager)

#### 核心思想

**职责**：管理APP用户与设备的绑定关系

**设计模式**：
- 关系管理：多对多关系
- 观察者模式：绑定变化通知

#### 关键接口

```cpp
class DeviceBindingManager {
    // 绑定设备
    std::string bindDevice(const std::string& userId, 
                          const std::string& deviceId,
                          const std::string& deviceName);
    
    // 解绑设备
    bool unbindDevice(const std::string& bindingId);
    
    // 获取用户设备
    std::vector<DeviceBinding> getUserDevices(const std::string& userId) const;
    
    // 获取设备用户
    std::vector<DeviceBinding> getDeviceUsers(const std::string& deviceId) const;
};
```

#### 实现细节

**绑定关系**：
- 一个用户可以绑定多个设备
- 一个设备可以被多个用户绑定
- 支持设备所有者权限
- 支持绑定激活/停用

**索引优化**：
- 用户ID → 绑定列表索引
- 设备ID → 绑定列表索引
- 快速查询

#### 测试方法

```cpp
// 创建设备绑定管理器
auto bindingManager = std::make_shared<DeviceBindingManager>();

// 绑定设备
std::string bindingId = bindingManager->bindDevice(
    "user_001", "device_001", "我的打印机"
);

// 获取用户设备
auto devices = bindingManager->getUserDevices("user_001");
```

## 模块间关系

```
DeviceDiscovery
    ↓ 发现设备
DeviceManager
    ↓ 注册设备
IDevice (VirtualDevice/RealDevice)
    ↓ 设备操作
TaskQueue
    ↓ 提交任务
HybridCoordinator (混合任务)
    ↓ 协调打印
DeviceManager
    ↓ 执行打印
Physical Device
```

## 测试程序使用

### 编译测试程序

```bash
cd build
cmake ..
cmake --build . --target test_device_manager
```

### 运行测试

```bash
./test_device_manager
```

### 测试菜单

程序提供交互式菜单，可以：
1. 单独测试每个模块
2. 运行所有测试
3. 查看设备列表
4. 查看任务列表

## 模块扩展指南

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

## 总结

设备管理系统采用**模块化设计**，每个模块职责清晰：

- ✅ **设备发现**：自动发现设备
- ✅ **设备管理**：管理设备生命周期
- ✅ **设备抽象**：统一的设备接口
- ✅ **任务队列**：管理打印任务
- ✅ **混合协调**：协调混合打印
- ✅ **设备绑定**：管理用户设备关系

所有模块都可以**独立测试**，便于理解和验证。

