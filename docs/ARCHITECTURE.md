# 设备管理系统架构文档

## 概述

本系统是一个完整的3D打印和UV打印管理系统，支持：
- FDM 3D打印
- UV打印
- 混合打印（FDM + UV）
- 创作者社区
- AI辅助设计
- 设备管理

参考了Bambu Studio和Cura的设计理念。

**完整框架设计请参考**: [完整框架设计文档](COMPLETE_ARCHITECTURE.md)

## 系统架构

### 整体架构图

```
┌─────────────────────────────────────────────────────────────┐
│                    Unity Application                         │
│              (用户界面、3D模型展示、交互设计)                  │
└───────────────────────┬───────────────────────────────────────┘
                        │ HTTP REST API (8080)
                        │ WebSocket (8081)
                        │
┌───────────────────────▼───────────────────────────────────────┐
│              Device Manager Service                            │
│              (独立进程，后台服务)                               │
│  ┌──────────────┬──────────────┬──────────────┬──────────────┐ │
│  │  REST API   │  WebSocket   │  TaskQueue  │   Binding    │ │
│  │   Server    │   Server     │             │   Manager    │ │
│  └──────┬───────┴──────┬───────┴──────┬────────┴──────┬──────┘ │
│         │              │              │                 │        │
│  ┌──────▼──────┐ ┌────▼──────┐ ┌────▼──────┐ ┌───────▼──────┐ │
│  │   Device    │ │  Hybrid   │ │  Device   │ │   Device     │ │
│  │   Manager   │ │Coordinator│ │ Discovery │ │   Binding    │ │
│  └──────┬──────┘ └────┬──────┘ └────┬──────┘ └───────┬──────┘ │
│         │             │              │                 │        │
│         └────────────┼──────────────┼─────────────────┘        │
│                      │              │                           │
│              ┌───────▼──────────────▼───────┐                  │
│              │        IDevice              │                  │
│              │      (Interface)             │                  │
│              └───────┬──────────────────────┘                  │
│                      │                                           │
│      ┌───────────────┼───────────────┐                         │
│      │               │               │                         │
│ ┌────▼──────┐ ┌──────▼──────┐ ┌─────▼──────┐                  │
│ │ Virtual   │ │   Real      │ │   Real     │                  │
│ │ Device    │ │   FDM       │ │    UV      │                  │
│ │(Enhanced) │ │  Device     │ │  Device   │                  │
│ └───────────┘ └─────────────┘ └────────────┘                  │
└────────────────────────────────────────────────────────────────┘
                        │
        ┌───────────────┴───────────────┐
        │                               │
┌───────▼──────┐              ┌─────────▼────────┐
│  FDM Printer │              │   UV Printer    │
│  (Physical)  │              │   (Physical)    │
└──────────────┘              └─────────────────┘
```

### 进程架构

设备管理系统作为**独立进程**运行，与Unity应用分离：

```
Unity App Process          Device Manager Process
┌──────────────┐          ┌──────────────────────┐
│              │  HTTP    │                      │
│  UI Layer    │◄────────►│  REST API Server     │
│              │  WS      │  WebSocket Server    │
│  Logic Layer │◄────────►│  Device Manager      │
│              │          │  Task Queue          │
│  3D Render   │          │  Hybrid Coordinator │
│              │          │  Binding Manager     │
└──────────────┘          └──────────────────────┘
                                      │
                           ┌──────────┴──────────┐
                           │                     │
                    ┌──────▼──────┐      ┌──────▼──────┐
                    │ FDM Device  │      │ UV Device   │
                    └─────────────┘      └─────────────┘
```

## 核心模块

### 1. 设备抽象层 (Device Layer)

#### IDevice 接口
- **位置**: `include/device/IDevice.h`
- **作用**: 定义所有设备必须实现的统一接口
- **关键方法**:
  - `connect()` / `disconnect()` - 连接管理
  - `startPrint()` / `pausePrint()` / `resumePrint()` / `cancelPrint()` - 打印控制
  - `setBedTemperature()` / `setNozzleTemperature()` - 温度控制（FDM）
  - `controlCuringLamp()` / `controlPlatform()` - UV设备控制
  - `getState()` - 获取设备状态

#### VirtualDevice 实现
- **位置**: `include/device/VirtualDevice.h`, `src/device/VirtualDevice.cpp`
- **作用**: 虚拟设备模拟器，用于测试和演示
- **特性**:
  - 模拟温度变化
  - 模拟打印进度
  - 模拟墨量消耗
  - 支持错误模拟

### 2. 设备发现模块 (Discovery Module)

#### DeviceDiscovery
- **位置**: `include/discovery/DeviceDiscovery.h`
- **功能**:
  - mDNS/Bonjour服务发现（模拟）
  - USB设备扫描（模拟）
  - 手动添加设备
  - 设备超时检测

**设计说明**:
- 实际实现中应使用：
  - Linux: avahi-client
  - macOS/Windows: dns_sd (Bonjour)
  - USB: libusb

### 3. 设备管理器 (Device Manager)

#### DeviceManager
- **位置**: `include/device/DeviceManager.h`
- **功能**:
  - 设备注册与注销
  - 设备状态监控
  - 状态历史记录
  - 日志记录

**状态监控流程**:
```
设备状态变化 → 回调通知 → 保存历史 → 写入日志 → WebSocket推送
```

### 4. 设备绑定管理器 (Device Binding Manager)

#### DeviceBindingManager
- **位置**: `include/binding/DeviceBindingManager.h`
- **功能**:
  - APP用户与设备绑定
  - 绑定关系管理
  - 用户设备列表查询
  - 绑定权限管理

**绑定流程**:
```
APP用户 → 扫描/添加设备 → 绑定设备 → 设置设备名称 → 开始使用
```

**绑定关系**:
- 一个用户可以绑定多个设备
- 一个设备可以被多个用户绑定（共享设备）
- 支持设备所有者权限
- 支持绑定激活/停用

### 5. 任务队列系统 (Task Queue)

#### TaskQueue
- **位置**: `include/queue/TaskQueue.h`
- **功能**:
  - 任务提交与排队
  - 优先级调度
  - 任务控制（暂停/恢复/取消）
  - 失败重试机制

**任务状态流转**:
```
Pending → Queued → Running → Completed
                    ↓
                  Paused
                    ↓
                  Failed → (Retry) → Queued
```

**优先级队列**:
- 使用 `std::priority_queue` 实现
- 优先级高的任务先执行
- 同优先级按创建时间排序

### 6. 混合打印协调器 (Hybrid Coordinator)

#### HybridCoordinator
- **位置**: `include/coordinator/HybridCoordinator.h`
- **功能**:
  - 解析混合任务
  - 协调FDM和UV打印顺序
  - 控制平台升降
  - 控制固化灯

**打印模式**:

1. **单模式FDM打印** (`PrintMode::FDM_Only`)
   - 纯FDM 3D打印
   - 直接打印.gcode文件

2. **单模式UV打印** (`PrintMode::UV_Only`)
   - 纯UV打印
   - 直接打印.raw文件

3. **混合打印模式** (`PrintMode::Hybrid`)
   - **阶段1**: FDM先打印支架/底座（全部FDM层）
   - **阶段2**: 等待FDM全部完成
   - **阶段3**: 准备平台（升起）
   - **阶段4**: UV在表面喷墨水（UV层）
   - **阶段5**: 激活固化灯 → 固化
   - **完成**

**混合打印流程**:
```
开始混合任务
    ↓
阶段1: FDM打印支架/底座（全部FDM层）
    ↓
等待FDM完成（100%）
    ↓
阶段2: 准备平台（升起到合适高度）
    ↓
阶段3: UV在表面喷墨水（UV层）
    ↓
阶段4: 激活固化灯（固化）
    ↓
完成
```

### 7. 虚拟设备增强 (Enhanced Virtual Device)

#### VirtualGCodeParser
- **位置**: `include/device/VirtualGCodeParser.h`
- **功能**:
  - 解析G-code文件
  - 提取打印参数（温度、速度、层数）
  - 估算打印时间
  - 支持真实G-code格式

**增强特性**:
- 基于G-code的进度计算（更真实）
- 支持层数追踪
- 支持温度参数提取
- 支持打印时间估算

#### VirtualDevice 增强
- G-code解析集成
- 基于真实G-code的进度模拟
- 更真实的打印过程
- 支持.raw文件（UV打印）

### 8. API服务层 (API Layer)

#### REST API Server
- **位置**: `include/api/RestApiServer.h`
- **端口**: 默认8080
- **主要端点**:
  - `GET /api/devices` - 获取设备列表
  - `GET /api/device?deviceId=xxx` - 获取设备信息
  - `GET /api/device/state?deviceId=xxx` - 获取设备状态
  - `GET /api/tasks` - 获取任务列表
  - `POST /api/task/submit` - 提交任务
  - `POST /api/task/pause` - 暂停任务
  - `POST /api/task/resume` - 恢复任务
  - `POST /api/task/cancel` - 取消任务
- `POST /api/device/bind` - 绑定设备到用户
- `POST /api/device/unbind` - 解绑设备
- `GET /api/user/devices?userId=xxx` - 获取用户的设备列表
- `GET /api/device/users?deviceId=xxx` - 获取设备的绑定用户

#### WebSocket Server
- **位置**: `include/api/WebSocketServer.h`
- **端口**: 默认8081
- **功能**:
  - 实时推送设备状态变化
  - 推送任务状态更新
  - 推送错误通知

## 数据流

### 设备发现流程
```
DeviceDiscovery (扫描) 
    → 发现设备 
    → 回调 DeviceManager::onDeviceDiscovered()
    → 创建 VirtualDevice 实例
    → 注册到 DeviceManager
    → 自动连接并开始监控
```

### 任务执行流程
```
MainApp 提交任务
    → TaskQueue::submitTask()
    → 加入优先级队列
    → TaskQueue::processLoop() 获取任务
    → 调用 TaskExecutor
    → IDevice::startPrint()
    → 设备执行打印
    → 完成/失败回调
    → TaskQueue::markTaskCompleted/Failed()
    → WebSocket 推送通知
```

### 混合打印流程
```
提交混合任务
    → HybridCoordinator::executeHybridTask()
    → 解析任务参数（FDM层、UV层）
    → 循环执行：
       1. executeFdmLayer() → 等待完成
       2. preparePlatformForUv() → 升起平台
       3. executeUvLayer() → 等待完成
       4. activateCuringLamp() → 固化
    → 所有层完成 → 标记任务完成
```

## 线程模型

系统采用多线程设计：

1. **主线程**: 程序入口，初始化所有模块
2. **设备发现线程**: `DeviceDiscovery::scanLoop()` - 定期扫描设备
3. **设备监控线程**: `VirtualDevice::monitorLoop()` - 每个设备一个监控线程
4. **任务处理线程**: `TaskQueue::processLoop()` - 处理任务队列
5. **混合协调线程**: `HybridCoordinator::coordinatorLoop()` - 协调混合任务
6. **REST API线程**: `RestApiServer::serverLoop()` - 处理HTTP请求
7. **WebSocket线程**: `WebSocketServer::serverLoop()` - 处理WebSocket连接

## 应用架构选择

### Qt vs Unity 架构对比

考虑到应用需要频繁进行文件操作、系统交互，以及需要集成AI Agent，推荐使用**Qt主应用 + Unity嵌入**的架构。

**架构对比**请参考: [架构对比文档](ARCHITECTURE_COMPARISON.md)

**推荐方案**：
- Qt作为主应用（负责UI、文件管理、系统交互）
- Unity嵌入Qt（负责3D渲染和模型展示）
- AI Agent独立服务（负责模型生成和参数调整）
- Device Manager独立服务（负责设备管理）

### Unity集成

设备管理系统作为**独立后台服务**运行，与主应用通过HTTP/WebSocket通信。

**参考设计**: Bambu Studio App的架构
- 设备管理作为独立服务
- 主应用通过API调用设备管理功能
- 在主应用UI中提供"设备管理"入口

详细集成指南请参考: [Unity集成文档](UNITY_INTEGRATION.md)

### AI Agent集成

AI Agent作为**独立服务**运行，提供模型生成、参数调整等功能。

详细设计请参考: [AI Agent集成文档](AI_AGENT_INTEGRATION.md)

### MCP Server架构

MCP Server作为**独立进程**，作为AI Agent与设备管理系统之间的中间层。

详细设计请参考: [MCP Server架构文档](MCP_SERVER_ARCHITECTURE.md)

### FDM Slicer Engine

FDM切片引擎，负责3D模型预处理和G-code生成。

**功能**：
- 几何预处理（网格修复、UV展开、布尔运算）
- 切片生成（支撑、填充、路径规划）
- G-code生成

**接口设计**: 参考 `include/slicer/IFDMSlicerEngine.h`

详细设计请参考: [完整框架设计文档](COMPLETE_ARCHITECTURE.md)

### UV RIP Engine

UV光栅化引擎，负责UV图像处理和打印指令生成。

**功能**：
- 2D → 2.5D映射
- 色彩管理（RGB → CMYK，白墨通道）
- 光栅化处理（边缘检测、图像分割、加网）
- 量化与压缩（2-bit量化、抖动算法）
- 分色与设备适配

**接口设计**: 参考 `include/rip/IUVRIPEngine.h`

详细设计请参考: [完整框架设计文档](COMPLETE_ARCHITECTURE.md)

### 混合打印预览与编辑

Unity中支持混合模式的预览和编辑功能。

**设计要点**：
- 预览模式：同时预览FDM部分和UV部分
- 编辑模式：可以同时编辑FDM模型和UV贴图
- 状态切换：在预览和编辑之间无缝切换

详细设计请参考: [完整框架设计文档](COMPLETE_ARCHITECTURE.md)

### 混合打印模式

支持两种混合打印技术方案：

1. **单设备混合打印**（SingleDevice）
   - 一台Hybrid设备同时支持FDM和UV
   - 共用一个打印平台
   - 通过打印头切换实现混合打印

2. **双设备混合打印**（DualDevice）
   - 两台独立设备（FDM + UV）
   - 共享打印平台
   - 通过平台传输系统实现混合打印

**架构设计**：
- FDMPrintProcessor：FDM打印处理器
- UVPrintProcessor：UV打印处理器
- PlatformTransferSystem：平台传输系统（双设备模式）
- HybridCoordinator：混合打印协调器（支持两种模式）

详细设计请参考: 
- [混合打印模式设计](HYBRID_PRINTING_MODES.md) - 两种模式的技术分析和对比
- [混合打印架构设计](HYBRID_PRINTING_ARCHITECTURE.md) - 完整架构设计

### Unity集成到Qt

Unity应用可以集成到Qt中，支持插件化架构。

详细技术方案请参考: 
- [Unity集成到Qt文档](UNITY_QT_INTEGRATION.md) - 基础集成技术
- [Unity功能集成文档](UNITY_FEATURE_INTEGRATION.md) - Unity功能在Qt中的使用方案

### 创作者社区

Unity作为创作者工具，通过插件系统集成到主应用中。

详细设计请参考: [创作者社区文档](CREATOR_COMMUNITY.md)

## 扩展指南

### 添加真实设备支持

1. 创建新的设备类，继承 `IDevice`:
```cpp
class RealFDMDevice : public IDevice {
    // 实现所有接口方法
    // 连接真实设备（串口/网络）
    // 解析设备协议
};
```

2. 在 `DeviceManager::onDeviceDiscovered()` 中根据设备类型创建对应实例:
```cpp
if (info.type == DeviceType::FDM) {
    auto device = std::make_shared<RealFDMDevice>(info);
    registerDevice(device);
}
```

### 集成真实mDNS/Bonjour

替换 `DeviceDiscovery::scanMDNS()` 实现：
- Linux: 使用 avahi-client
- macOS/Windows: 使用 dns_sd

### 集成真实USB扫描

替换 `DeviceDiscovery::scanUSB()` 实现：
- 使用 libusb 枚举USB设备
- 识别打印机设备（VID/PID）

## 参考资源

- [Bambu Studio](https://github.com/bambulab/BambuStudio) - 设备管理参考
- [Cura](https://github.com/Ultimaker/Cura) - 任务队列参考
- [mDNS规范](https://tools.ietf.org/html/rfc6762)
- [WebSocket协议](https://tools.ietf.org/html/rfc6455)

