# 完整系统架构图

## 系统整体架构

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Qt Application (主应用)                                │
│  ┌─────────────────────────────────────────────────────────────────────────┐ │
│  │  UI层                                                                   │ │
│  │  - 菜单栏、工具栏                                                      │ │
│  │  - 文件管理                                                            │ │
│  │  - 社区管理                                                            │ │
│  │  - 参数设置面板                                                        │ │
│  └─────────────────────────────────────────────────────────────────────────┘ │
│  ┌─────────────────────────────────────────────────────────────────────────┐ │
│  │  Unity集成层 (NeXTMakeStudio)                                          │ │
│  │  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐  │ │
│  │  │ UV模式编辑器     │  │ 3D模式编辑器     │  │ 混合模式编辑器   │  │ │
│  │  │ (独立)           │  │ (独立)           │  │ (预览+编辑)      │  │ │
│  │  └──────────────────┘  └──────────────────┘  └──────────────────┘  │ │
│  │  ┌──────────────────────────────────────────────────────────────────┐ │ │
│  │  │  功能桥接层 (NeXTMakeStudioBridge)                                │ │ │
│  │  └──────────────────────────────────────────────────────────────────┘ │ │
│  └─────────────────────────────────────────────────────────────────────────┘ │
│  ┌─────────────────────────────────────────────────────────────────────────┐ │
│  │  服务客户端层                                                           │ │
│  │  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐              │ │
│  │  │ Slicer       │  │ RIP          │  │ Device      │              │ │
│  │  │ Client       │  │ Client       │  │ Manager     │              │ │
│  │  │              │  │              │  │ Client      │              │ │
│  │  └──────────────┘  └──────────────┘  └──────────────┘              │ │
│  └─────────────────────────────────────────────────────────────────────────┘ │
└──────────────────────────────┬───────────────────────────────────────────────┘
                               │ HTTP REST API / WebSocket
                               │
        ┌──────────────────────┼──────────────────────┬──────────────────────┐
        │                      │                      │                      │
        ▼                      ▼                      ▼                      ▼
┌──────────────┐      ┌──────────────┐      ┌──────────────┐      ┌──────────────┐
│   Device     │      │   FDM       │      │   UV         │      │   AI         │
│   Manager    │      │   Slicer    │      │   RIP        │      │   Agent      │
│   Service    │      │   Engine    │      │   Engine     │      │   Service    │
│   (8080/8081)│      │   (8083)    │      │   (8084)     │      │   (8085)     │
│              │      │             │      │              │      │              │
│ 设备管理      │      │ 切片处理     │      │ 图像处理      │      │ AI辅助       │
│ 任务执行      │      │ G-code生成   │      │ 打印指令生成   │      │ 模型生成     │
└──────┬───────┘      └─────────────┘      └─────────────┘      └──────┬───────┘
       │                                                                    │
       │                                                                    │
       ▼                                                                    ▼
┌──────────────┐                                                    ┌──────────────┐
│   MCP        │                                                    │   AI Model   │
│   Server     │                                                    │   (Hunyuan)  │
│   (8082)     │                                                    └──────────────┘
│              │
│ AI Agent网关 │
└──────────────┘
       │
       │
       ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                          Physical Devices                                    │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐                      │
│  │  FDM         │  │  UV         │  │  Hybrid      │                      │
│  │  Printer     │  │  Printer    │  │  Printer     │                      │
│  │              │  │              │  │              │                      │
│  │ 3D打印       │  │ UV打印       │  │ FDM+UV       │                      │
│  └──────────────┘  └──────────────┘  └──────────────┘                      │
└─────────────────────────────────────────────────────────────────────────────┘
```

## 服务职责划分

### Device Manager Service (8080/8081)

**职责**：
- 设备发现与注册
- 设备状态监控
- 任务队列管理
- 混合打印协调
- 设备绑定管理
- API服务提供

**输入**：
- 已切片的G-code文件（FDM）
- 已处理的打印指令（UV）
- 混合打印任务配置

**输出**：
- 设备状态通知
- 任务状态通知
- 打印完成通知

### FDM Slicer Engine (8083)

**职责**：
- 几何预处理
- 切片生成
- G-code生成

**输入**：
- 3D模型文件（STL/OBJ/3MF）

**输出**：
- G-code文件
- 打印预览图
- 打印参数（时间、材料用量）

### UV RIP Engine (8084)

**职责**：
- 2D→2.5D映射
- 色彩管理
- 光栅化处理
- 打印指令生成

**输入**：
- UV图像文件（SVG/PNG）

**输出**：
- 打印指令文件
- 分色通道文件
- 打印预览图

### AI Agent Service (8085)

**职责**：
- 3D模型生成
- 参数调整建议
- 设计优化

**输入**：
- 用户需求描述
- 设计参数

**输出**：
- 3D模型
- 优化建议

### MCP Server (8082)

**职责**：
- AI Agent与设备管理系统的中间层
- 协议转换
- 安全控制

## 完整数据流

### FDM打印完整流程

```
用户在Unity中设计3D模型
    ↓
Qt Application
    ↓
调用FDM Slicer Engine (8083)
    ├─→ 几何预处理
    ├─→ 切片生成
    └─→ 生成G-code文件
    ↓
Qt Application
    ↓
提交任务到Device Manager (8080)
    ├─→ POST /api/task/submit
    └─→ TaskQueue.submitTask()
    ↓
Device Manager Service
    ├─→ 任务排队
    ├─→ FDMPrintProcessor.executePrint()
    ├─→ 设备预热
    ├─→ 开始打印
    └─→ 等待完成
    ↓
WebSocket通知 (8081)
    └─→ 打印完成
    ↓
Qt Application更新UI
```

### UV打印完整流程

```
用户在Unity中设计UV贴图
    ↓
Qt Application
    ↓
调用UV RIP Engine (8084)
    ├─→ 2D→2.5D映射
    ├─→ 色彩管理
    ├─→ 光栅化处理
    └─→ 生成打印指令
    ↓
Qt Application
    ↓
提交任务到Device Manager (8080)
    ├─→ POST /api/task/submit
    └─→ TaskQueue.submitTask()
    ↓
Device Manager Service
    ├─→ 任务排队
    ├─→ UVPrintProcessor.executePrint()
    ├─→ 墨量检查
    ├─→ 平台准备
    ├─→ 开始打印
    └─→ 固化
    ↓
WebSocket通知 (8081)
    └─→ 打印完成
    ↓
Qt Application更新UI
```

### 混合打印完整流程

```
用户在Unity混合模式中设计项目
    ↓
Qt Application
    ↓
并行调用：
    ├─→ FDM Slicer Engine (8083)
    │   └─→ 生成G-code
    │
    └─→ UV RIP Engine (8084)
        └─→ 生成打印指令
    ↓
Qt Application
    ↓
提交混合任务到Device Manager (8080)
    ├─→ POST /api/task/submit (type=Hybrid)
    └─→ HybridCoordinator.executeHybridTask()
    ↓
Device Manager Service
    ├─→ 根据模式选择流程
    │   ├─→ SingleDevice: 打印头切换
    │   └─→ DualDevice: 平台传输
    ├─→ FDM打印阶段
    ├─→ UV打印阶段
    └─→ 完成
    ↓
WebSocket通知 (8081)
    └─→ 打印完成
    ↓
Qt Application更新UI
```

## 服务间通信

### Qt Application ↔ Device Manager Service

```
通信方式：HTTP REST API + WebSocket

请求：
  POST http://localhost:8080/api/task/submit
  {
    "type": "FDM",
    "deviceId": "fdm_001",
    "filePath": "/path/to/model.gcode",
    "priority": "Normal"
  }

通知：
  ws://localhost:8081
  {
    "type": "task_status",
    "taskId": "task_001",
    "status": "completed"
  }
```

### Qt Application ↔ FDM Slicer Engine

```
通信方式：HTTP REST API

请求：
  POST http://localhost:8083/api/slicer/slice
  {
    "modelPath": "/path/to/model.stl",
    "outputPath": "/path/to/output.gcode",
    "params": { ... }
  }

响应：
  {
    "success": true,
    "gcodePath": "/path/to/output.gcode",
    "estimatedTime": 120.5,
    "materialUsage": 45.2
  }
```

### Qt Application ↔ UV RIP Engine

```
通信方式：HTTP REST API

请求：
  POST http://localhost:8084/api/rip/process
  {
    "imagePath": "/path/to/image.png",
    "outputPath": "/path/to/output",
    "params": { ... }
  }

响应：
  {
    "success": true,
    "outputPath": "/path/to/output",
    "channelFiles": { ... },
    "estimatedTime": 30.5
  }
```

## 项目结构（完整系统）

```
完整系统/
├── DeviceManager/                      # Device Manager Service (当前项目)
│   ├── include/
│   │   ├── device/
│   │   ├── discovery/
│   │   ├── queue/
│   │   ├── coordinator/
│   │   ├── binding/
│   │   └── api/
│   ├── src/
│   ├── tests/
│   └── docs/
│
├── FDMSlicerEngine/                    # FDM Slicer Engine (独立项目)
│   ├── include/
│   │   └── slicer/
│   ├── src/
│   └── docs/
│
├── UVRIPEngine/                        # UV RIP Engine (独立项目)
│   ├── include/
│   │   └── rip/
│   ├── src/
│   └── docs/
│
├── QtApplication/                      # Qt主应用 (独立项目)
│   ├── src/
│   │   ├── ui/
│   │   ├── unity/
│   │   └── services/
│   └── docs/
│
├── UnityProject/                       # Unity工程 (NeXTMakeStudio)
│   └── Assets/
│
└── MCPServer/                          # MCP Server (独立项目)
    ├── include/
    └── src/
```

## Device Manager Service 独立架构

**详细架构请参考**: [Device Manager Service 独立架构](DEVICE_MANAGER_ARCHITECTURE.md)

## 总结

### 服务职责清晰

- **Device Manager Service**: 设备管理和任务执行
- **FDM Slicer Engine**: 3D模型切片处理
- **UV RIP Engine**: UV图像处理
- **AI Agent Service**: AI辅助设计
- **MCP Server**: AI Agent网关

### 服务独立性

- 每个服务都是独立进程
- 通过HTTP REST API通信
- 可以独立开发、测试、部署

### Device Manager Service 边界

- ✅ 负责设备管理和任务执行
- ❌ 不负责切片和图像处理（由独立服务负责）
