# 架构重构说明：打印处理器拆分

## 重构原因

将FDM和UV打印设备的处理逻辑从混合打印协调器中拆分出来，形成独立的打印处理器模块。

## 重构优势

### 1. 单一职责原则

- **FDMPrintProcessor**：专门处理FDM（3D打印）设备
- **UVPrintProcessor**：专门处理UV打印设备
- **HybridCoordinator**：只负责协调，不直接处理设备

### 2. 代码复用

- FDM和UV处理器可以在以下场景复用：
  - 单独FDM打印任务
  - 单独UV打印任务
  - 混合打印任务

### 3. 易于维护

- 每个模块职责清晰
- 修改FDM逻辑不影响UV逻辑
- 修改UV逻辑不影响FDM逻辑

### 4. 易于测试

- 可以独立测试FDM处理器
- 可以独立测试UV处理器
- 混合协调器测试更简单

## 新架构

```
打印处理架构
├── FDMPrintProcessor (FDM打印处理器)
│   ├── 设备状态检查
│   ├── 温度预热控制
│   ├── 打印任务执行
│   └── 打印进度监控
│
├── UVPrintProcessor (UV打印处理器)
│   ├── 设备状态检查
│   ├── 墨量检查
│   ├── 平台准备
│   ├── 打印任务执行
│   └── 固化灯控制
│
└── HybridCoordinator (混合打印协调器)
    ├── 协调FDM和UV打印顺序
    ├── 调用FDM处理器
    ├── 调用UV处理器
    └── 管理混合任务状态
```

## 使用场景

### 场景1：单独FDM打印

```cpp
// 创建FDM处理器
auto fdmProcessor = std::make_shared<FDMPrintProcessor>(deviceManager);

// 执行FDM打印
fdmProcessor->executePrint("fdm_device_001", "/path/to/model.gcode", 60.0, 210.0);
```

### 场景2：单独UV打印

```cpp
// 创建UV处理器
auto uvProcessor = std::make_shared<UVPrintProcessor>(deviceManager);

// 执行UV打印
uvProcessor->executePrint("uv_device_001", "/path/to/image.raw", 10.0, 100.0, 5000);
```

### 场景3：混合打印

```cpp
// 创建混合协调器（内部会创建FDM和UV处理器）
auto coordinator = std::make_shared<HybridCoordinator>(deviceManager, taskQueue);

// 执行混合任务
PrintTask hybridTask;
hybridTask.type = TaskType::Hybrid;
hybridTask.hybridParams.fdmDeviceId = "fdm_001";
hybridTask.hybridParams.uvDeviceId = "uv_001";
coordinator->executeHybridTask(hybridTask);
```

## 模块接口

### FDMPrintProcessor

```cpp
class FDMPrintProcessor {
    // 执行打印
    bool executePrint(const std::string& deviceId, const std::string& filePath,
                     double bedTemp = 60.0, double nozzleTemp = 210.0);
    
    // 设备就绪检查
    bool isDeviceReady(const std::string& deviceId) const;
    
    // 预热设备
    bool warmUpDevice(const std::string& deviceId, double bedTemp, 
                     double nozzleTemp, int timeoutMs = 120000);
    
    // 打印控制
    bool pausePrint(const std::string& deviceId);
    bool resumePrint(const std::string& deviceId);
    bool cancelPrint(const std::string& deviceId);
    
    // 进度监控
    double getPrintProgress(const std::string& deviceId) const;
    bool waitForCompletion(const std::string& deviceId, int timeoutMs = 600000);
};
```

### UVPrintProcessor

```cpp
class UVPrintProcessor {
    // 执行打印
    bool executePrint(const std::string& deviceId, const std::string& filePath,
                     double platformHeight = 10.0, double curingIntensity = 100.0,
                     int curingTimeMs = 5000);
    
    // 设备就绪检查
    bool isDeviceReady(const std::string& deviceId) const;
    
    // 墨量检查
    bool checkInkLevel(const std::string& deviceId, double minInkLevel = 10.0) const;
    
    // 平台准备
    bool preparePlatform(const std::string& deviceId, double height, int timeoutMs = 5000);
    
    // 固化灯控制
    bool activateCuringLamp(const std::string& deviceId, double intensity, int durationMs);
    
    // 打印控制
    bool pausePrint(const std::string& deviceId);
    bool resumePrint(const std::string& deviceId);
    bool cancelPrint(const std::string& deviceId);
    
    // 进度监控
    double getPrintProgress(const std::string& deviceId) const;
    bool waitForCompletion(const std::string& deviceId, int timeoutMs = 600000);
};
```

## 迁移指南

### 从旧代码迁移

**旧代码**（在HybridCoordinator中直接处理）：
```cpp
// 直接操作设备
auto device = m_deviceManager->getDevice(deviceId);
device->setBedTemperature(60.0);
device->startPrint(filePath);
```

**新代码**（使用处理器）：
```cpp
// 使用FDM处理器
m_fdmProcessor->executePrint(deviceId, filePath, 60.0, 210.0);
```

## 总结

通过拆分打印处理器，实现了：

- ✅ **职责分离**：每个模块职责清晰
- ✅ **代码复用**：FDM和UV处理器可以在多种场景使用
- ✅ **易于维护**：修改一个模块不影响其他模块
- ✅ **易于测试**：可以独立测试每个处理器
- ✅ **易于扩展**：未来可以轻松添加新的打印类型

