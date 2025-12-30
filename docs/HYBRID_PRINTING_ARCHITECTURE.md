# 混合打印架构设计

## 架构总览

```
混合打印系统
├── 混合打印模式
│   ├── 单设备混合打印 (SingleDevice)
│   │   └── Hybrid设备（FDM + UV共用一个平台）
│   │
│   └── 双设备混合打印 (DualDevice)
│       ├── FDM设备
│       ├── UV设备
│       └── 平台传输系统
│
├── 打印处理器
│   ├── FDMPrintProcessor
│   │   └── FDM设备处理
│   │
│   └── UVPrintProcessor
│       └── UV设备处理
│
└── 混合打印协调器
    ├── HybridCoordinator
    ├── 模式选择
    ├── 单设备流程控制
    └── 双设备流程控制
```

## 详细架构图

```
┌─────────────────────────────────────────────────────────────┐
│              HybridCoordinator (混合打印协调器)              │
│  ┌──────────────────────────────────────────────────────┐  │
│  │  模式选择                                            │  │
│  │  - SingleDevice: 单设备混合打印                      │  │
│  │  - DualDevice: 双设备混合打印                       │  │
│  └──────────────────────────────────────────────────────┘  │
│  ┌──────────────────────────────────────────────────────┐  │
│  │  单设备混合打印流程                                   │  │
│  │  1. FDM打印（Hybrid设备）                            │  │
│  │  2. 切换打印头                                       │  │
│  │  3. UV打印（Hybrid设备）                            │  │
│  │  4. 固化                                             │  │
│  └──────────────────────────────────────────────────────┘  │
│  ┌──────────────────────────────────────────────────────┐  │
│  │  双设备混合打印流程                                   │  │
│  │  1. FDM打印（FDM设备）                              │  │
│  │  2. 平台传输（PlatformTransferSystem）              │  │
│  │  3. UV打印（UV设备）                                │  │
│  │  4. 固化                                             │  │
│  └──────────────────────────────────────────────────────┘  │
└──────────────┬──────────────────────────────────────────────┘
               │
    ┌──────────┼──────────┐
    │          │          │
    ▼          ▼          ▼
┌─────────┐ ┌─────────┐ ┌──────────────┐
│   FDM   │ │   UV    │ │   Platform   │
│Processor│ │Processor│ │ Transfer     │
│         │ │         │ │ System       │
└────┬────┘ └────┬────┘ └──────┬───────┘
     │           │              │
     ▼           ▼              ▼
┌─────────┐ ┌─────────┐ ┌──────────────┐
│  FDM    │ │   UV    │ │   Transfer   │
│ Device  │ │ Device  │ │   Hardware   │
└─────────┘ └─────────┘ └──────────────┘
     │           │
     └───────────┘
         │
    ┌────▼────┐
    │ Hybrid  │
    │ Device  │
    │(Single) │
    └─────────┘
```

## 数据流

### 单设备混合打印数据流

```
任务提交
    ↓
HybridCoordinator
    ↓
判断模式：SingleDevice
    ↓
executeHybridSingleDevice()
    ↓
FDMPrintProcessor.executePrint()
    ├─→ Hybrid设备（FDM模式）
    └─→ 打印完成
    ↓
切换打印头（2秒）
    ↓
UVPrintProcessor.executePrint()
    ├─→ Hybrid设备（UV模式）
    ├─→ 打印完成
    └─→ 固化
    ↓
完成
```

### 双设备混合打印数据流

```
任务提交
    ↓
HybridCoordinator
    ↓
判断模式：DualDevice
    ↓
executeHybridDualDevice()
    ↓
FDMPrintProcessor.executePrint()
    ├─→ FDM设备
    └─→ 打印完成
    ↓
PlatformTransferSystem.transferToUV()
    ├─→ 平台传输
    └─→ 位置验证
    ↓
UVPrintProcessor.executePrint()
    ├─→ UV设备
    ├─→ 打印完成
    └─→ 固化
    ↓
完成
```

## 模块设计

### 1. HybridCoordinator（混合打印协调器）

**职责**：
- 根据模式选择处理流程
- 协调FDM和UV打印
- 管理混合任务状态

**关键方法**：
```cpp
bool executeHybridTask(const PrintTask& task);
bool executeHybridSingleDevice(const HybridTaskState& state);
bool executeHybridDualDevice(const HybridTaskState& state);
bool transferPlatform(const HybridTaskState& state);
```

### 2. FDMPrintProcessor（FDM打印处理器）

**职责**：
- 处理FDM设备的所有操作
- 温度预热
- 打印执行

**使用场景**：
- 单独FDM打印
- 单设备混合打印（FDM阶段）
- 双设备混合打印（FDM阶段）

### 3. UVPrintProcessor（UV打印处理器）

**职责**：
- 处理UV设备的所有操作
- 墨量检查
- 平台准备
- 固化灯控制

**使用场景**：
- 单独UV打印
- 单设备混合打印（UV阶段）
- 双设备混合打印（UV阶段）

### 4. PlatformTransferSystem（平台传输系统）

**职责**：
- 平台在设备间传输
- 位置验证
- 位置校准

**使用场景**：
- 双设备混合打印（平台传输）

## 配置示例

### 单设备混合打印配置

```cpp
PrintTask task;
task.type = TaskType::Hybrid;
task.hybridParams.mode = HybridPrintMode::SingleDevice;
task.hybridParams.hybridDeviceId = "hybrid_printer_001";
task.hybridParams.fdmLayerCount = 10;
task.hybridParams.uvLayerCount = 5;
task.hybridParams.printheadSwitchTimeMs = 2000;
```

### 双设备混合打印配置

```cpp
PrintTask task;
task.type = TaskType::Hybrid;
task.hybridParams.mode = HybridPrintMode::DualDevice;
task.hybridParams.fdmDeviceId = "fdm_printer_001";
task.hybridParams.uvDeviceId = "uv_printer_001";
task.hybridParams.requiresPlatformTransfer = true;
task.hybridParams.fdmLayerCount = 10;
task.hybridParams.uvLayerCount = 5;
```

## 扩展性设计

### 1. 模式扩展

未来可以添加更多模式：
```cpp
enum class HybridPrintMode {
    SingleDevice,   // 单设备混合打印
    DualDevice,     // 双设备混合打印
    MultiDevice,    // 多设备混合打印（未来）
    Sequential      // 顺序混合打印（未来）
};
```

### 2. 平台传输系统扩展

可以支持多种传输方式：
- 机械传输系统
- 机器人传输
- 传送带系统

### 3. 打印头切换扩展

单设备模式可以支持：
- 自动切换
- 手动切换
- 多打印头同时工作

## 实现优先级

### 阶段1：基础架构（已完成）
- ✅ FDM和UV处理器分离
- ✅ 混合打印协调器基础框架
- ✅ 类型定义扩展

### 阶段2：单设备混合打印（优先实现）
- ⏳ 单设备模式流程实现
- ⏳ 打印头切换逻辑
- ⏳ 测试和验证

### 阶段3：双设备混合打印（扩展实现）
- ⏳ 平台传输系统实现
- ⏳ 双设备模式流程实现
- ⏳ 位置同步和验证
- ⏳ 测试和验证

## 总结

架构设计支持两种混合打印模式：

1. **单设备混合打印**（推荐优先实现）
   - 技术可行性高
   - 实现相对简单
   - 精度高

2. **双设备混合打印**（扩展实现）
   - 灵活性高
   - 需要平台传输系统
   - 实现复杂度较高

**架构特点**：
- ✅ 模块化设计，职责清晰
- ✅ 可扩展性强，支持未来扩展
- ✅ 代码复用，处理器可在多种场景使用
- ✅ 配置化，通过配置选择模式

