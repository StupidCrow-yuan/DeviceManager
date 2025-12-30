# Device Manager Service

一个支持UV打印、FDM打印以及混合打印的设备管理系统。

## 功能特性

### 1. 打印机发现与注册
- 自动扫描局域网 UV/FDM 打印机（Bonjour/mDNS/USB）
- 支持手动添加设备（IP/MAC/Serial）

### 2. 设备状态监控
- 实时上报：在线/离线、墨量、温度、错误码
- 历史状态日志存储

### 3. 混合同步协调
- 对 Hybrid 任务，协调 UV 与 FDM 打印顺序
- 控制固化灯、平台升降等外设

### 4. 统一作业队列
- 接收 MainApp 提交的 .gcode / .raw 任务
- 支持优先级、暂停/恢复、失败重试

### 5. 远程 API 与通知
- 提供 REST/gRPC 接口供插件或移动端调用
- 推送打印完成/错误通知（WebSocket / 系统通知）

## 架构设计

```
DeviceManager/
├── include/              # 头文件
│   ├── device/          # 设备相关接口
│   ├── discovery/       # 设备发现模块
│   ├── queue/           # 任务队列
│   ├── coordinator/     # 混合打印协调器
│   ├── api/             # API服务
│   └── common/          # 通用工具
├── src/                 # 源文件
└── tests/               # 测试文件
```

## 编译

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

## 使用示例

```bash
./device_manager --port 8080
```

## 架构文档

### 核心架构（推荐先阅读）
- [Device Manager Service 独立架构](docs/DEVICE_MANAGER_ARCHITECTURE.md) - **Device Manager Service的独立架构和边界**
- [完整系统架构](docs/COMPLETE_SYSTEM_ARCHITECTURE.md) - **整个系统的架构图**
- [Device Manager Service 流程图](docs/DEVICE_MANAGER_FLOWCHARTS.md) - **各种流程图**
- [Bambu Studio对比分析](docs/BAMBU_STUDIO_COMPARISON.md) - **与Bambu Studio的对比和改进建议**
- [设备管理改进方案](docs/DEVICE_MANAGER_IMPROVEMENTS.md) - **批次管理、电源管理等改进方案**
- [系统架构](docs/ARCHITECTURE.md) - 整体架构设计

### 集成方案
- [Unity集成到Qt](docs/UNITY_QT_INTEGRATION.md) - Unity集成到Qt技术方案
- [Unity功能集成](docs/UNITY_FEATURE_INTEGRATION.md) - Unity功能在Qt中的使用方案
- [Unity集成](docs/UNITY_INTEGRATION.md) - Unity集成指南
- [创作者社区](docs/CREATOR_COMMUNITY.md) - 创作者社区架构设计

### 后端服务
- [完整框架设计](docs/COMPLETE_ARCHITECTURE.md) - **完整框架设计（推荐先阅读）**
- [混合模式设计](docs/HYBRID_MODE_DESIGN.md) - 混合模式预览与编辑设计
- [混合打印模式](docs/HYBRID_PRINTING_MODES.md) - **混合打印技术方案分析**
- [混合打印架构](docs/HYBRID_PRINTING_ARCHITECTURE.md) - **混合打印架构设计**
- [架构重构说明](docs/ARCHITECTURE_REFACTOR.md) - 打印处理器拆分说明
- [多喷头架构设计](docs/MULTI_PRINTHEAD_ARCHITECTURE.md) - **单设备多喷头架构设计**
- [多喷头流程图](docs/MULTI_PRINTHEAD_FLOWCHARTS.md) - **多喷头流程图**
- [FDM Slicer Engine接口](include/slicer/IFDMSlicerEngine.h) - FDM切片引擎接口定义
- [UV RIP Engine接口](include/rip/IUVRIPEngine.h) - UV光栅化引擎接口定义
- [AI Agent集成](docs/AI_AGENT_INTEGRATION.md) - AI Agent集成设计
- [MCP Server架构](docs/MCP_SERVER_ARCHITECTURE.md) - MCP Server架构设计

### 使用指南
- [快速开始](docs/QUICK_START.md) - **快速开始指南（推荐先阅读）**
- [设备管理系统完整架构](docs/DEVICE_MANAGER_COMPLETE_ARCHITECTURE.md) - **🌟 最新完整架构文档（推荐）**
- [BambuStudio集成更新](docs/BAMBU_STUDIO_INTEGRATION_UPDATE.md) - **BambuStudio集成更新说明**
- [BambuStudio增强说明](docs/BAMBU_STUDIO_ENHANCEMENTS.md) - **基于BambuStudio的增强功能**
- [设备管理模块详解](docs/DEVICE_MANAGER_MODULE.md) - **设备管理系统模块详解**
- [设备管理测试说明](docs/DEVICE_MANAGER_TESTING.md) - 测试程序说明
- [测试用例](docs/DEVICE_MANAGER_TEST_CASES.md) - **完整测试用例文档**
- [迁移指南](docs/DEVICE_MANAGER_MIGRATION_GUIDE.md) - 从虚拟设备迁移到真实设备
- [文档索引](docs/README.md) - 所有文档的索引

## 参考

- [Bambu Studio](https://github.com/bambulab/BambuStudio)
- [Cura](https://github.com/Ultimaker/Cura)

