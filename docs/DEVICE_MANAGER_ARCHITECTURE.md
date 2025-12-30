# Device Manager Service 独立架构设计

## Device Manager Service 定位

**Device Manager Service** 是一个**独立的服务进程**，负责设备管理和打印任务执行。

**职责边界**：
- ✅ 设备发现与注册
- ✅ 设备状态监控
- ✅ 任务队列管理
- ✅ 混合打印协调
- ✅ 设备绑定管理
- ❌ **不包含**：FDM Slicer Engine（独立服务）
- ❌ **不包含**：UV RIP Engine（独立服务）

## Device Manager Service 完整架构

```
┌─────────────────────────────────────────────────────────────────┐
│              Device Manager Service (独立进程)                     │
│              Port: 8080 (REST API), 8081 (WebSocket)              │
│                                                                   │
│  ┌─────────────────────────────────────────────────────────────┐ │
│  │  API层（所有外部请求的入口）                                  │ │
│  │  ┌──────────────┐  ┌──────────────┐                        │ │
│  │  │ REST API     │  │ WebSocket    │                        │ │
│  │  │ Server       │  │ Server       │                        │ │
│  │  │ (8080)       │  │ (8081)       │                        │ │
│  │  └──────┬───────┘  └──────┬───────┘                        │ │
│  │         │                 │                                  │ │
│  │         └─────────┬───────┘                                  │ │
│  │                   │                                          │ │
│  │         ┌─────────┼─────────┬─────────┬─────────┐            │ │
│  │         │         │         │         │         │            │ │
│  │         ▼         ▼         ▼         ▼         ▼            │ │
│  └─────────┼─────────┼─────────┼─────────┼─────────┼──────────┘ │
│            │         │         │         │         │              │
│  ┌─────────┴─────────┴─────────┴─────────┴─────────┴────────┐ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  设备发现模块 (DeviceDiscovery)                        │ │ │
│  │  │  - mDNS/Bonjour扫描（模拟）                            │ │ │
│  │  │  - USB设备扫描（模拟）                                 │ │ │
│  │  │  - 手动添加设备                                        │ │ │
│  │  │  - 设备超时检测                                        │ │ │
│  │  │  ┌──────────────────────────────────────────────────┐ │ │ │
│  │  │  │  发现设备后通知 → DeviceManager                   │ │ │ │
│  │  │  └──────────────────────────────────────────────────┘ │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  设备管理模块 (DeviceManager)                           │ │ │
│  │  │  - 设备注册与注销                                        │ │ │
│  │  │  - 设备连接管理                                          │ │ │
│  │  │  - 设备状态监控                                          │ │ │
│  │  │  - 历史状态记录                                          │ │ │
│  │  │  ┌──────────────────────────────────────────────────┐ │ │ │
│  │  │  │  使用设备抽象层 (IDevice)                         │ │ │ │
│  │  │  │  ┌──────────────┐  ┌──────────────┐            │ │ │ │
│  │  │  │  │ Virtual      │  │ Real FDM     │            │ │ │ │
│  │  │  │  │ Device       │  │ Device       │            │ │ │ │
│  │  │  │  │ (已实现)     │  │ (待实现)     │            │ │ │ │
│  │  │  │  └──────────────┘  └──────────────┘            │ │ │ │
│  │  │  │  ┌──────────────┐                              │ │ │ │
│  │  │  │  │ Real UV      │                              │ │ │ │
│  │  │  │  │ Device       │                              │ │ │ │
│  │  │  │  │ (待实现)     │                              │ │ │ │
│  │  │  │  └──────────────┘                              │ │ │ │
│  │  │  │  ┌──────────────────────────────────────────┐ │ │ │ │
│  │  │  │  │  多喷头支持                                │ │ │ │ │
│  │  │  │  │  - getPrintheads() 获取喷头列表           │ │ │ │ │
│  │  │  │  │  - switchPrinthead() 切换喷头             │ │ │ │ │
│  │  │  │  │  - executeMultiPrintheadGCode() 多喷头GCODE│ │ │ │ │
│  │  │  │  │  支持的喷头组合：                          │ │ │ │ │
│  │  │  │  │  - 纯UV多喷头（CMYKW五色）                │ │ │ │ │
│  │  │  │  │  - 纯FDM多喷头（双色）                    │ │ │ │ │
│  │  │  │  │  - UV和FDM混合组合                        │ │ │ │ │
│  │  │  │  │  - 复杂混合组合（多FDM+多UV）              │ │ │ │ │
│  │  │  │  └──────────────────────────────────────────┘ │ │ │ │
│  │  │  └──────────────────────────────────────────────────┘ │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  任务队列模块 (TaskQueue)                              │ │ │
│  │  │  - 任务提交                                              │ │ │
│  │  │  - 优先级调度                                            │ │ │
│  │  │  - 任务控制（暂停/恢复/取消）                            │ │ │
│  │  │  - 失败重试                                              │ │ │
│  │  │  - 批次任务支持（新增）                                  │ │ │
│  │  │  ┌──────────────────────────────────────────────────┐ │ │ │
│  │  │  │  根据任务类型调用：                               │ │ │ │
│  │  │  │  - FDM任务 → FDMPrintProcessor                   │ │ │ │
│  │  │  │  - UV任务 → UVPrintProcessor                     │ │ │ │
│  │  │  │  - Hybrid任务 → HybridCoordinator                │ │ │ │
│  │  │  │  多喷头任务支持：                                 │ │ │ │
│  │  │  │  - 单喷头任务（指定printheadId）                 │ │ │ │
│  │  │  │  - 多喷头任务（useMultiPrinthead=true，GCODE切换）│ │ │ │
│  │  │  └──────────────────────────────────────────────────┘ │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  打印处理器（独立模块）                                  │ │ │
│  │  │  ┌──────────────┐  ┌──────────────┐                    │ │ │
│  │  │  │ FDM Print   │  │ UV Print     │                    │ │ │
│  │  │  │ Processor   │  │ Processor    │                    │ │ │
│  │  │  │             │  │              │                    │ │ │
│  │  │  │ - 设备预热  │  │ - 墨量检查   │                    │ │ │
│  │  │  │ - 打印执行  │  │ - 平台准备   │                    │ │ │
│  │  │  │ - 进度监控  │  │ - 打印执行   │                    │ │ │
│  │  │  │             │  │ - 固化控制   │                    │ │ │
│  │  │  └──────┬──────┘  └──────┬──────┘                    │ │ │
│  │  │         │                │                            │ │ │
│  │  │         └────────┬───────┘                            │ │ │
│  │  │                  │                                      │ │ │
│  │  │                  ▼                                      │ │ │
│  │  │         ┌──────────────────┐                          │ │ │
│  │  │         │ DeviceManager    │                          │ │ │
│  │  │         │ (获取设备实例)   │                          │ │ │
│  │  │         └──────────────────┘                          │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  混合打印协调模块 (HybridCoordinator)                  │ │ │
│  │  │  - 单设备混合打印（喷头切换）                          │ │ │
│  │  │  - 双设备混合打印（平台传输）                            │ │ │
│  │  │  ┌──────────────────────────────────────────────────┐ │ │ │
│  │  │  │  调用打印处理器：                                 │ │ │ │
│  │  │  │  - 调用 FDMPrintProcessor 执行FDM打印            │ │ │ │
│  │  │  │  - 调用 UVPrintProcessor 执行UV打印              │ │ │ │
│  │  │  │  - 调用 PlatformTransferSystem 处理平台传输      │ │ │ │
│  │  │  │  单设备混合打印流程：                             │ │ │ │
│  │  │  │  1. 切换到FDM喷头 → FDM打印                     │ │ │ │
│  │  │  │  2. 切换到UV喷头 → UV打印                       │ │ │ │
│  │  │  │  3. 固化完成                                      │ │ │ │
│  │  │  └──────────────────────────────────────────────────┘ │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  批次管理模块 (BatchManager) - 新增                    │ │ │
│  │  │  - 批次创建和管理                                      │ │ │
│  │  │  - 批次间隔控制（默认5分钟）                            │ │ │
│  │  │  - 最大并发设备数限制（默认3台）                        │ │ │
│  │  │  - 最大设备数限制（默认6台）                            │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  电源管理模块 (PowerManager) - 新增                    │ │ │
│  │  │  - 设备功耗配置管理                                      │ │ │
│  │  │  - 电源容量管理（默认2000W）                            │ │ │
│  │  │  - 功耗计算（空闲、热床加热、打印中）                    │ │ │
│  │  │  - 电源容量检查和过载保护                                │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  │  ┌────────────────────────────────────────────────────────┐ │ │
│  │  │  设备绑定模块 (DeviceBindingManager)                    │ │ │
│  │  │  - 用户设备绑定（用户操作，可在任何时候进行）            │ │ │
│  │  │  - 绑定关系查询                                          │ │ │
│  │  │  - 绑定管理                                              │ │ │
│  │  │  ┌──────────────────────────────────────────────────┐ │ │ │
│  │  │  │  流程：                                            │ │ │ │
│  │  │  │  1. 设备发现（DeviceDiscovery）                   │ │ │ │
│  │  │  │  2. 设备注册（DeviceManager）                      │ │ │ │
│  │  │  │  3. 用户绑定（DeviceBindingManager）               │ │ │ │
│  │  │  └──────────────────────────────────────────────────┘ │ │ │
│  │  └────────────────────────────────────────────────────────┘ │ │
│  │                                                              │ │
│  └──────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────┘
                          │
        ┌─────────────────┼─────────────────┐
        │                 │                 │
        ▼                 ▼                 ▼
┌──────────────┐  ┌──────────────┐  ┌──────────────┐
│  FDM         │  │  UV         │  │  Hybrid      │
│  Printer     │  │  Printer    │  │  Printer     │
│  (Physical)  │  │  (Physical) │  │  (Physical)  │
└──────────────┘  └──────────────┘  └──────────────┘
```

## Device Manager Service 文件结构

```
DeviceManager/                          # Device Manager Service 项目
├── include/                            # 头文件
│   ├── common/                         # 通用类型
│   │   └── types.h                     # 类型定义（DeviceType, DeviceStatus等）
│   │
│   ├── device/                         # 设备相关
│   │   ├── IDevice.h                  # 设备接口（支持多喷头）
│   │   ├── VirtualDevice.h            # 虚拟设备实现（支持多喷头）
│   │   ├── DeviceManager.h            # 设备管理器
│   │   └── VirtualGCodeParser.h       # G-code解析器
│   │
│   ├── discovery/                      # 设备发现
│   │   ├── IDeviceDiscovery.h           # 发现接口
│   │   └── DeviceDiscovery.h           # 发现实现
│   │
│   ├── queue/                          # 任务队列
│   │   └── TaskQueue.h                 # 任务队列（支持批次任务）
│   │
│   ├── coordinator/                   # 混合协调
│   │   ├── HybridCoordinator.h        # 混合协调器
│   │   ├── FDMPrintProcessor.h        # FDM打印处理器
│   │   ├── UVPrintProcessor.h         # UV打印处理器
│   │   └── PlatformTransferSystem.h   # 平台传输系统
│   │
│   ├── batch/                          # 批次管理（新增）
│   │   └── BatchManager.h             # 批次管理器
│   │
│   ├── power/                          # 电源管理（新增）
│   │   └── PowerManager.h             # 电源管理器
│   │
│   ├── binding/                        # 设备绑定
│   │   └── DeviceBindingManager.h     # 绑定管理器
│   │
│   └── api/                            # API服务
│       ├── RestApiServer.h             # REST API服务器
│       └── WebSocketServer.h          # WebSocket服务器
│
├── src/                                # 源文件
│   ├── device/                         # 设备实现
│   │   ├── VirtualDevice.cpp
│   │   ├── DeviceManager.cpp
│   │   └── VirtualGCodeParser.cpp
│   │
│   ├── discovery/                      # 设备发现实现
│   │   └── DeviceDiscovery.cpp
│   │
│   ├── queue/                          # 任务队列实现
│   │   └── TaskQueue.cpp
│   │
│   ├── coordinator/                   # 混合协调实现
│   │   ├── HybridCoordinator.cpp
│   │   ├── FDMPrintProcessor.cpp
│   │   ├── UVPrintProcessor.cpp
│   │   └── PlatformTransferSystem.cpp
│   │
│   ├── batch/                          # 批次管理实现（新增）
│   │   └── BatchManager.cpp
│   │
│   ├── power/                          # 电源管理实现（新增）
│   │   └── PowerManager.cpp
│   │
│   ├── binding/                        # 设备绑定实现
│   │   └── DeviceBindingManager.cpp
│   │
│   └── api/                            # API服务实现
│       ├── RestApiServer.cpp
│       └── WebSocketServer.cpp
│
├── tests/                              # 测试程序
│   ├── test_device_manager.cpp          # 基础功能测试
│   ├── test_device_manager_complete.cpp # 完整功能测试
│   └── test_multi_printhead.cpp        # 多喷头专项测试（新增）
│
├── examples/                           # 示例程序
│   └── example_usage.cpp                # 使用示例
│
├── docs/                                # 文档
│   └── (各种文档)
│
├── src/main.cpp                        # 主程序入口
├── CMakeLists.txt                      # 构建配置
└── README.md                           # 项目说明
```

## Device Manager Service 在整个系统中的位置

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        完整系统架构                                       │
│                                                                          │
│  ┌───────────────────────────────────────────────────────────────────┐ │
│  │  Qt Application (主应用)                                           │ │
│  │  - UI层                                                           │ │
│  │  - Unity集成层                                                    │ │
│  │  - 服务客户端层                                                   │ │
│  └───────────────────────────────────────────────────────────────────┘ │
│                          │                                               │
│        ┌─────────────────┼─────────────────┬─────────────────┐         │
│        │                 │                 │                 │         │
│        ▼                 ▼                 ▼                 ▼         │
│  ┌──────────┐      ┌──────────┐      ┌──────────┐      ┌──────────┐ │
│  │ Device   │      │  FDM     │      │   UV     │      │   AI     │ │
│  │ Manager  │      │  Slicer  │      │   RIP    │      │  Agent   │ │
│  │ Service  │      │  Engine  │      │  Engine  │      │ Service  │ │
│  │(8080/8081)│      │  (8083)  │      │  (8084)  │      │  (8085)  │ │
│  └──────────┘      └──────────┘      └──────────┘      └──────────┘ │
│        │                                                              │
│        │ 设备管理、任务执行                                            │
│        ▼                                                              │
│  ┌──────────┐                                                         │
│  │ Physical│                                                         │
│  │ Devices │                                                         │
│  └──────────┘                                                         │
└─────────────────────────────────────────────────────────────────────────┘
```

## Device Manager Service 职责边界

### ✅ Device Manager Service 负责

1. **设备发现与注册**
   - 扫描局域网设备
   - USB设备扫描
   - 手动添加设备

2. **设备管理**
   - 设备注册与注销
   - 设备连接管理
   - 设备状态监控

3. **任务队列管理**
   - 任务提交与排队
   - 优先级调度
   - 任务控制（暂停/恢复/取消）

4. **混合打印协调**
   - 单设备混合打印协调
   - 双设备混合打印协调
   - 平台传输管理

5. **设备绑定管理**
   - 用户设备绑定
   - 绑定关系查询

6. **API服务**
   - REST API接口
   - WebSocket实时通知

### ❌ Device Manager Service 不负责

1. **FDM切片处理**
   - 由独立的 FDM Slicer Engine (8083) 负责
   - Device Manager 只接收已切片的 G-code 文件

2. **UV图像处理**
   - 由独立的 UV RIP Engine (8084) 负责
   - Device Manager 只接收已处理的打印指令

3. **3D模型生成**
   - 由主应用或AI Agent负责

4. **UV贴图设计**
   - 由主应用（Unity）负责

## Device Manager Service 与其他服务的关系

```
┌─────────────────────────────────────────────────────────────┐
│              Qt Application (主应用)                         │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  用户操作                                               │ │
│  │  - 在Unity中设计3D模型/UV贴图                          │ │
│  │  - 准备打印                                             │ │
│  └────────────────────────────────────────────────────────┘ │
│                          │                                     │
│                          ▼                                     │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  后端处理                                               │ │
│  │  1. 调用FDM Slicer Engine处理3D模型                    │ │
│  │  2. 调用UV RIP Engine处理UV贴图                        │ │
│  └────────────────────────────────────────────────────────┘ │
│                          │                                     │
│                          ▼                                     │
│  ┌────────────────────────────────────────────────────────┐ │
│  │  提交打印任务                                           │ │
│  │  - FDM任务：提交G-code到Device Manager                │ │
│  │  - UV任务：提交打印指令到Device Manager                │ │
│  │  - Hybrid任务：提交混合任务到Device Manager             │ │
│  └────────────────────────────────────────────────────────┘ │
│                          │                                     │
│                          ▼                                     │
┌──────────────────────────┼──────────────────────────────────────┐
│  Device Manager Service  │                                      │
│  ┌───────────────────────▼──────────────────────────────────┐ │
│  │  接收任务                                                │ │
│  │  - 任务入队                                              │ │
│  │  - 调度执行                                              │ │
│  │  - 执行打印                                              │ │
│  └──────────────────────────────────────────────────────────┘ │
└────────────────────────────────────────────────────────────────┘
                          │
                          ▼
                    Physical Devices
```

## 数据流

### 完整打印流程（FDM）

```
用户在Unity中设计3D模型
    ↓
Qt调用FDM Slicer Engine (8083)
    ├─→ 几何预处理
    ├─→ 切片生成
    └─→ 生成G-code
    ↓
Qt提交任务到Device Manager (8080)
    ├─→ TaskQueue.submitTask()
    └─→ 任务排队
    ↓
Device Manager执行打印
    ├─→ FDMPrintProcessor.executePrint()
    ├─→ 设备预热
    ├─→ 开始打印
    └─→ 等待完成
    ↓
打印完成
    ├─→ WebSocket通知 (8081)
    └─→ 任务完成
```

### 完整打印流程（UV）

```
用户在Unity中设计UV贴图
    ↓
Qt调用UV RIP Engine (8084)
    ├─→ 2D→2.5D映射
    ├─→ 色彩管理
    ├─→ 光栅化处理
    └─→ 生成打印指令
    ↓
Qt提交任务到Device Manager (8080)
    ├─→ TaskQueue.submitTask()
    └─→ 任务排队
    ↓
Device Manager执行打印
    ├─→ UVPrintProcessor.executePrint()
    ├─→ 墨量检查
    ├─→ 平台准备
    ├─→ 开始打印
    └─→ 固化
    ↓
打印完成
    ├─→ WebSocket通知 (8081)
    └─→ 任务完成
```

### 完整打印流程（混合打印）

```
用户在Unity混合模式中设计项目
    ↓
Qt并行调用：
    ├─→ FDM Slicer Engine (8083) → 生成G-code
    └─→ UV RIP Engine (8084) → 生成打印指令
    ↓
Qt提交混合任务到Device Manager (8080)
    ├─→ HybridCoordinator.executeHybridTask()
    └─→ 根据模式选择流程
    ↓
Device Manager执行混合打印
    ├─→ 单设备模式：打印头切换
    └─→ 双设备模式：平台传输
    ↓
打印完成
    ├─→ WebSocket通知 (8081)
    └─→ 任务完成
```

## 模块依赖关系

```
DeviceManager Service
    │
    ├─→ API层（入口层）
    │   ├─→ RestApiServer
    │   │   ├─→ DeviceManager
    │   │   ├─→ TaskQueue
    │   │   ├─→ HybridCoordinator
    │   │   └─→ DeviceBindingManager
    │   │
    │   └─→ WebSocketServer
    │       └─→ 无依赖（独立通知）
    │
    ├─→ DeviceDiscovery (设备发现)
    │   └─→ 无依赖
    │   └─→ 发现设备后通知 → DeviceManager
    │
    ├─→ DeviceManager (设备管理)
    │   ├─→ DeviceDiscovery (监听设备发现)
    │   └─→ IDevice (设备抽象层，底层实现)
    │       ├─→ VirtualDevice (已实现)
    │       ├─→ RealFDMDevice (待实现)
    │       └─→ RealUVDevice (待实现)
    │
    ├─→ TaskQueue (任务队列)
    │   ├─→ DeviceManager (获取设备)
    │   ├─→ FDMPrintProcessor (执行FDM任务)
    │   ├─→ UVPrintProcessor (执行UV任务)
    │   └─→ HybridCoordinator (执行混合任务)
    │
    ├─→ FDMPrintProcessor (FDM打印处理器)
    │   └─→ DeviceManager (获取FDM设备实例)
    │
    ├─→ UVPrintProcessor (UV打印处理器)
    │   └─→ DeviceManager (获取UV设备实例)
    │
    ├─→ HybridCoordinator (混合打印协调)
    │   ├─→ DeviceManager (获取设备)
    │   ├─→ TaskQueue (提交任务)
    │   ├─→ FDMPrintProcessor (调用FDM打印)
    │   ├─→ UVPrintProcessor (调用UV打印)
    │   └─→ PlatformTransferSystem (平台传输)
    │
    ├─→ PlatformTransferSystem (平台传输系统)
    │   └─→ DeviceManager (获取设备位置信息)
    │
    └─→ DeviceBindingManager (设备绑定)
        └─→ 无依赖（独立模块，用户操作）
        └─→ 流程：设备发现 → 设备注册 → 用户绑定
```

## 正确的执行流程

### 1. 设备发现和注册流程

```
设备发现模块 (DeviceDiscovery)
    │
    ├─→ 启动扫描（mDNS/USB/手动）
    │
    └─→ 发现设备
        │
        └─→ 通知 DeviceManager
            │
            └─→ DeviceManager 注册设备
                │
                └─→ 创建设备实例（使用IDevice接口）
                    │
                    └─→ 设备就绪，可以绑定和使用
```

### 2. 设备绑定流程（用户操作）

```
用户通过API请求绑定设备
    │
    └─→ API层 → DeviceBindingManager
        │
        └─→ 检查设备是否存在（通过DeviceManager）
            │
            ├─→ 设备不存在 → 返回错误
            │
            └─→ 设备存在
                │
                └─→ 创建绑定关系
                    │
                    └─→ 绑定成功
```

**注意**：设备绑定是用户操作，可以在设备发现和注册后的任何时候进行，不是打印流程的一部分。

### 3. 打印任务执行流程（支持多喷头）

```
用户提交打印任务（通过API）
    │
    └─→ API层 → TaskQueue
        │
        └─→ 任务入队（按优先级）
            │
            └─→ TaskQueue调度执行
                │
                ├─→ FDM任务
                │   ├─→ 单喷头任务（指定printheadId）
                │   │   └─→ device->switchPrinthead(printheadId)
                │   │       └─→ device->startPrint()
                │   │
                │   └─→ 多喷头任务（useMultiPrinthead=true）
                │       └─→ device->executeMultiPrintheadGCode()
                │           └─→ 解析GCODE，处理T命令切换喷头
                │
                ├─→ UV任务
                │   ├─→ 单喷头任务（指定printheadId）
                │   │   └─→ device->switchPrinthead(printheadId)
                │   │       └─→ device->startPrint()
                │   │
                │   └─→ 多喷头任务（useMultiPrinthead=true）
                │       └─→ device->executeMultiPrintheadGCode()
                │           └─→ 解析GCODE，处理T命令切换喷头
                │
                └─→ Hybrid任务
                    └─→ HybridCoordinator.executeHybridTask()
                        ├─→ 单设备模式
                        │   ├─→ 切换到FDM喷头
                        │   │   └─→ FDMPrintProcessor.executePrint()
                        │   ├─→ 切换到UV喷头
                        │   │   └─→ UVPrintProcessor.executePrint()
                        │   └─→ 固化完成
                        │
                        └─→ 双设备模式
                            ├─→ 调用 FDMPrintProcessor
                            ├─→ 调用 PlatformTransferSystem
                            └─→ 调用 UVPrintProcessor
```

### 4. 混合打印协调说明

**混合打印协调模块（HybridCoordinator）不包含单独的FDM或UV打印逻辑**，而是：

- **调用** FDMPrintProcessor 执行FDM打印
- **调用** UVPrintProcessor 执行UV打印
- **协调** 打印顺序和同步
- **管理** 平台传输（双设备模式）

这样的设计：
- ✅ 职责清晰：HybridCoordinator只负责协调，不包含具体打印逻辑
- ✅ 代码复用：FDM和UV打印逻辑可以在单独打印和混合打印中复用
- ✅ 易于维护：修改FDM/UV打印逻辑只需要修改对应的Processor

## 接口定义

### REST API接口

```
GET  /api/devices                    # 获取设备列表
GET  /api/device?deviceId=xxx        # 获取设备信息
GET  /api/device/state?deviceId=xxx  # 获取设备状态
POST /api/task/submit                # 提交任务
GET  /api/tasks                      # 获取任务列表
GET  /api/task?taskId=xxx            # 获取任务信息
POST /api/task/pause                 # 暂停任务
POST /api/task/resume                # 恢复任务
POST /api/task/cancel                # 取消任务
POST /api/device/bind                # 绑定设备
POST /api/device/unbind              # 解绑设备
```

### WebSocket接口

```
ws://localhost:8081
    ├─→ 设备状态变化通知
    └─→ 任务状态变化通知
```

## 架构设计要点

### 1. API层是入口，不是流程的一部分

- **API层**（REST API + WebSocket）是所有外部请求的**统一入口**
- 不是执行流程的一部分，而是**调用**各个功能模块
- 类似于Bambu Studio的API层，负责接收请求并分发到对应的模块

### 2. 设备抽象层是底层实现，不在流程中

- **设备抽象层（IDevice）**是底层实现，被DeviceManager使用
- 不在执行流程中，而是作为**实现细节**存在
- DeviceManager通过IDevice接口操作设备，不关心具体实现（VirtualDevice或RealDevice）

### 3. 混合打印协调调用打印处理器，不包含打印逻辑

- **HybridCoordinator**只负责协调，不包含具体的FDM或UV打印逻辑
- 通过**调用**FDMPrintProcessor和UVPrintProcessor来执行打印
- 这样设计的好处：
  - 代码复用：单独打印和混合打印使用相同的打印逻辑
  - 职责清晰：HybridCoordinator只负责协调，Processor负责具体打印
  - 易于维护：修改打印逻辑只需要修改对应的Processor

### 4. 设备绑定是用户操作，不是流程的一部分

- **设备绑定**是用户操作，可以在设备发现和注册后的**任何时候**进行
- 正确的流程：
  1. 设备发现（DeviceDiscovery）
  2. 设备注册（DeviceManager）
  3. 用户绑定（DeviceBindingManager，可选，用户操作）
- 绑定不是打印流程的必需步骤，只是用于管理用户和设备的关联关系

### 5. 任务队列是调度中心

- **TaskQueue**负责任务调度，根据任务类型调用对应的处理器
- FDM任务 → FDMPrintProcessor
- UV任务 → UVPrintProcessor
- Hybrid任务 → HybridCoordinator（再调用对应的Processor）

## 当前系统的特殊需求

### 1. 单独设备：多喷头组合

**需求描述**：
- 设备中会有多种喷头组合，包括：
  - **纯UV喷头组合**：多个UV喷头（如CMYKW五色UV喷头）
  - **纯FDM喷头组合**：多个FDM喷头（如双色FDM打印）
  - **UV和FDM混合组合**：一台设备同时包含FDM和UV喷头
  - **复杂混合组合**：多个FDM喷头 + 多个UV喷头
- 喷头的串联用标准的GCODE工作流处理

**设计要点**：
- 设备抽象层需要支持多喷头管理
- 通过标准GCODE工作流控制喷头切换（T0, T1, T2等命令）
- 支持单设备内部的多喷头协调
- 支持单喷头任务和多喷头任务

**详细文档**：
- [多喷头架构设计](MULTI_PRINTHEAD_ARCHITECTURE.md) - 多喷头架构详细说明
- [多喷头流程图](MULTI_PRINTHEAD_FLOWCHARTS.md) - 多喷头流程图

### 2. 多设备管理：中心调度

**需求描述**：
- 批量制造的中心多设备管理
- 多设备做单独任务处理
- 由中心设备统一调度

**设计要点**：
- 中心调度系统统一管理所有设备
- 每个设备独立执行任务
- 中心系统负责任务分配和监控

## 与Bambu Studio的对比

参考：[Bambu Studio 多设备管理文档](https://wiki.bambulab.com/zh/software/bambu-studio/multi-device-management)

### 相同点
- ✅ 设备自动发现和管理
- ✅ 多设备任务分配
- ✅ 设备状态监控
- ✅ 任务队列管理

### 不同点（当前系统优势）
- ✅ **混合打印支持**：Bambu Studio不支持，当前系统支持
- ✅ **多喷头组合**：支持单设备多喷头，通过GCODE工作流处理
- ✅ **中心调度**：支持批量制造的中心多设备管理

### 需要补充的功能
- ⚠️ **批次管理**：参考Bambu Studio，需要添加批次管理模块
- ⚠️ **电源管理**：需要添加电源容量检查和功耗计算
- ⚠️ **批次间隔**：需要添加批次间隔控制
- ⚠️ **设备数量限制**：需要添加最大设备数限制（Bambu Studio限制6台）

**详细对比和改进方案请参考**：[Bambu Studio对比分析](BAMBU_STUDIO_COMPARISON.md) 和 [改进方案](DEVICE_MANAGER_IMPROVEMENTS.md)

## 总结

**Device Manager Service** 是一个**独立的服务进程**，专注于：

- ✅ 设备管理和监控
- ✅ 任务队列和执行
- ✅ 混合打印协调（调用打印处理器，不包含打印逻辑）
- ✅ API服务提供（统一入口）
- ✅ 多喷头设备支持（特殊需求）
- ✅ 中心调度管理（特殊需求）

**不包含**：
- ❌ FDM切片处理（由FDM Slicer Engine负责）
- ❌ UV图像处理（由UV RIP Engine负责）

**架构特点**：
- ✅ 模块化设计，职责清晰
- ✅ API层作为统一入口，调用各个模块
- ✅ 设备抽象层作为底层实现，不在流程中
- ✅ **多喷头支持**：完整支持各种喷头组合场景
  - 纯UV多喷头（CMYKW五色）
  - 纯FDM多喷头（双色）
  - UV和FDM混合组合
  - 复杂混合组合（多FDM + 多UV）
- ✅ 混合打印协调调用打印处理器，代码复用
- ✅ 设备绑定是用户操作，不在执行流程中
- ✅ 批次管理和电源管理（参考Bambu Studio）
- ✅ 可以独立测试和部署
- ✅ 便于后期集成真实设备
- ✅ 支持多喷头设备和中心调度（特殊需求）

**多喷头设计要点**：
- ✅ 通过标准GCODE工作流处理喷头切换（T0, T1, T2等命令）
- ✅ 支持单喷头任务和多喷头任务
- ✅ 设备初始化时自动配置喷头（根据设备类型和ID）
- ✅ 喷头切换有延迟模拟（2秒，可配置）
- ✅ 支持喷头状态监控和管理

**详细文档**：
- [多喷头架构设计](MULTI_PRINTHEAD_ARCHITECTURE.md) - 详细的多喷头架构说明
- [多喷头流程图](MULTI_PRINTHEAD_FLOWCHARTS.md) - 各种多喷头场景的流程图

**下一步改进**：
- 添加批次管理模块（参考Bambu Studio）
- 添加电源管理模块
- 增强多喷头设备支持
- 优化中心调度算法

