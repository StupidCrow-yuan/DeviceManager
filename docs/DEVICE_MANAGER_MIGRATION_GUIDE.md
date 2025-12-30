# Device Manager Service 迁移指南

## 概述

本文档说明如何将Device Manager Service从虚拟设备迁移到真实设备，以及如何集成到完整系统中。

## Device Manager Service 边界

### ✅ Device Manager Service 负责

- 设备发现与注册
- 设备状态监控
- 任务队列管理
- 混合打印协调
- 设备绑定管理
- API服务提供

### ❌ Device Manager Service 不负责

- FDM切片处理（由FDM Slicer Engine负责）
- UV图像处理（由UV RIP Engine负责）

## 当前状态

### 已实现

- ✅ 虚拟设备（VirtualDevice）
- ✅ 设备发现（模拟）
- ✅ 设备管理
- ✅ 任务队列
- ✅ 混合打印协调（单设备和双设备模式）
- ✅ 设备绑定
- ✅ API服务（框架）

### 待实现

- ⏳ 真实设备支持（RealDevice）
- ⏳ 真实设备发现（mDNS/Bonjour/USB）
- ⏳ API服务完整实现（REST/WebSocket）

## 迁移到真实设备

### 步骤1：实现真实设备接口

创建真实设备类，实现`IDevice`接口：

```cpp
// include/device/RealFDMDevice.h
class RealFDMDevice : public IDevice {
public:
    RealFDMDevice(const DeviceInfo& info);
    
    // 实现所有IDevice接口方法
    bool connect() override;
    void disconnect() override;
    std::future<bool> startPrint(const std::string& filePath) override;
    // ... 其他方法
};
```

### 步骤2：实现设备通信协议

根据设备类型实现通信协议：

```cpp
// src/device/RealFDMDevice.cpp
bool RealFDMDevice::connect() {
    // 根据设备信息连接
    // - 网络设备：TCP/IP连接
    // - USB设备：串口连接
    // - 其他协议：实现对应协议
}
```

### 步骤3：修改设备发现

在`DeviceDiscovery`中实现真实的设备发现：

```cpp
// src/discovery/DeviceDiscovery.cpp
void DeviceDiscovery::startScanning() {
    // 实现真实的mDNS/Bonjour扫描
    // 实现真实的USB设备扫描
}
```

### 步骤4：在DeviceManager中注册

修改`DeviceManager::onDeviceDiscovered()`：

```cpp
void DeviceManager::onDeviceDiscovered(const DeviceInfo& info) {
    std::shared_ptr<IDevice> device;
    
    if (info.type == DeviceType::FDM) {
        device = std::make_shared<RealFDMDevice>(info);
    } else if (info.type == DeviceType::UV) {
        device = std::make_shared<RealUVDevice>(info);
    } else if (info.type == DeviceType::Hybrid) {
        device = std::make_shared<RealHybridDevice>(info);
    }
    
    registerDevice(device);
}
```

## 集成到完整系统

### Device Manager Service 在系统中的位置

```
完整系统
├── Qt Application (主应用)
│   └── 调用Device Manager Service API
│
├── Device Manager Service (当前项目)
│   └── 设备管理和任务执行
│
├── FDM Slicer Engine (独立服务)
│   └── 3D模型切片处理
│
├── UV RIP Engine (独立服务)
│   └── UV图像处理
│
└── Physical Devices
    └── 真实打印机
```

### 集成步骤

1. **保持Device Manager Service独立**
   - 作为独立进程运行
   - 通过REST API和WebSocket通信

2. **Qt Application调用**
   - 通过REST API提交任务
   - 通过WebSocket接收通知

3. **与其他服务协调**
   - FDM Slicer Engine处理3D模型
   - UV RIP Engine处理UV图像
   - Device Manager Service执行打印

## 测试策略

### 阶段1：虚拟设备测试（当前）

- 使用VirtualDevice测试所有功能
- 验证架构设计
- 验证工作流程

### 阶段2：真实设备测试

- 实现RealDevice
- 连接真实设备测试
- 验证设备通信

### 阶段3：完整系统集成

- 集成所有服务
- 端到端测试
- 性能测试

## 文件结构（修正后）

```
DeviceManager/                          # Device Manager Service 项目
├── include/                            # 头文件
│   ├── common/                         # 通用类型
│   │   └── types.h
│   ├── device/                         # 设备相关
│   │   ├── IDevice.h                  # 设备接口
│   │   ├── VirtualDevice.h            # 虚拟设备（已实现）
│   │   ├── RealFDMDevice.h            # 真实FDM设备（待实现）
│   │   ├── RealUVDevice.h             # 真实UV设备（待实现）
│   │   ├── RealHybridDevice.h         # 真实Hybrid设备（待实现）
│   │   ├── DeviceManager.h
│   │   └── VirtualGCodeParser.h
│   ├── discovery/                      # 设备发现
│   │   ├── IDeviceDiscovery.h
│   │   └── DeviceDiscovery.h
│   ├── queue/                          # 任务队列
│   │   └── TaskQueue.h
│   ├── coordinator/                    # 混合协调
│   │   ├── HybridCoordinator.h
│   │   ├── FDMPrintProcessor.h
│   │   ├── UVPrintProcessor.h
│   │   └── PlatformTransferSystem.h
│   ├── binding/                        # 设备绑定
│   │   └── DeviceBindingManager.h
│   └── api/                            # API服务
│       ├── RestApiServer.h
│       └── WebSocketServer.h
│
├── src/                                # 源文件
│   └── (对应include结构)
│
├── tests/                              # 测试程序
│   ├── test_device_manager.cpp         # 基础测试
│   └── test_device_manager_complete.cpp # 完整测试
│
└── docs/                               # 文档
    └── (各种文档)
```

**注意**：`slicer/`和`rip/`不在DeviceManager项目中，它们是独立的服务。

## 总结

Device Manager Service是一个**独立的服务**，专注于设备管理和任务执行。通过清晰的边界定义，可以：

- ✅ 独立开发和测试
- ✅ 独立部署和运行
- ✅ 便于后期集成真实设备
- ✅ 便于与其他服务协调

