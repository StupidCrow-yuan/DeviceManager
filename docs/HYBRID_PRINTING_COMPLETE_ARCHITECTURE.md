# 混合打印完整架构设计

## 两种混合打印技术方案

### 方案1：单设备混合打印（Hybrid Device）

**技术描述**：
- 一台打印机同时集成FDM和UV打印头
- 共用一个打印平台
- FDM打印填充物后，UV打印头在同一平台上继续喷墨

**可行性**：⭐⭐⭐⭐⭐ **高**

**优势**：
- ✅ 设备集成度高，操作简单
- ✅ 无需设备间协调，减少同步问题
- ✅ 平台位置固定，精度高
- ✅ 成本相对较低

**挑战**：
- ⚠️ 设备复杂度高（需要同时集成FDM和UV系统）
- ⚠️ 打印头切换需要时间（约2秒）

### 方案2：双设备混合打印（Dual Device）

**技术描述**：
- 两台独立的打印机（FDM和UV）
- 共享同一个打印平台（可移动平台）
- FDM打印完成后，平台移动到UV打印机位置，UV继续打印

**可行性**：⭐⭐⭐⭐ **较高**

**优势**：
- ✅ 设备独立，维护简单
- ✅ 可以分别升级FDM和UV设备
- ✅ 灵活性高，可以单独使用

**挑战**：
- ⚠️ 需要精确的平台定位和同步
- ⚠️ 设备间协调复杂
- ⚠️ 成本较高（两台设备 + 传输系统）
- ⚠️ 需要平台传输系统

## 完整架构图

```
┌─────────────────────────────────────────────────────────────────┐
│                    Device Manager Service                        │
│  ┌───────────────────────────────────────────────────────────┐ │
│  │  HybridCoordinator (混合打印协调器)                        │ │
│  │  ┌─────────────────────────────────────────────────────┐ │ │
│  │  │  模式选择                                            │ │ │
│  │  │  if (mode == SingleDevice)                           │ │ │
│  │  │      executeHybridSingleDevice()                     │ │ │
│  │  │  else                                                │ │ │
│  │  │      executeHybridDualDevice()                       │ │ │
│  │  └─────────────────────────────────────────────────────┘ │ │
│  └───────────────────────────────────────────────────────────┘ │
│  ┌───────────────────────────────────────────────────────────┐ │
│  │  打印处理器层                                             │ │
│  │  ┌──────────────────┐  ┌──────────────────┐            │ │
│  │  │ FDMPrintProcessor│  │ UVPrintProcessor│            │ │
│  │  │                  │  │                  │            │ │
│  │  │ - 温度预热       │  │ - 墨量检查       │            │ │
│  │  │ - 打印执行       │  │ - 平台准备       │            │ │
│  │  │ - 进度监控       │  │ - 打印执行       │            │ │
│  │  │                  │  │ - 固化灯控制     │            │ │
│  │  └──────────────────┘  └──────────────────┘            │ │
│  └───────────────────────────────────────────────────────────┘ │
│  ┌───────────────────────────────────────────────────────────┐ │
│  │  平台传输系统 (双设备模式)                                │ │
│  │  ┌─────────────────────────────────────────────────────┐ │ │
│  │  │ PlatformTransferSystem                              │ │ │
│  │  │ - 平台传输                                          │ │ │
│  │  │ - 位置验证                                          │ │ │
│  │  │ - 位置校准                                          │ │ │
│  │  └─────────────────────────────────────────────────────┘ │ │
│  └───────────────────────────────────────────────────────────┘ │
└───────────────────────┬───────────────────────────────────────────┘
                        │
        ┌───────────────┼───────────────┐
        │               │               │
        ▼               ▼               ▼
┌──────────────┐ ┌──────────────┐ ┌──────────────┐
│  Hybrid      │ │  FDM        │ │  UV          │
│  Device      │ │  Device     │ │  Device      │
│  (Single)    │ │  (Dual)     │ │  (Dual)      │
│              │ │              │ │              │
│ FDM + UV     │ │ FDM Only    │ │ UV Only      │
│ 共用一个平台  │ │              │ │              │
└──────────────┘ └──────┬───────┘ └──────┬───────┘
                        │                │
                        └────────┬───────┘
                                 │
                        ┌─────────▼─────────┐
                        │  Platform       │
                        │  Transfer       │
                        │  System         │
                        └─────────────────┘
```

## 数据流图

### 单设备混合打印数据流

```
任务提交 (mode = SingleDevice)
    ↓
HybridCoordinator.executeHybridTask()
    ↓
判断模式：SingleDevice
    ↓
executeHybridSingleDevice()
    ↓
阶段1：FDM打印
    ├─→ 切换到FDM打印头（2秒）
    ├─→ FDMPrintProcessor.executePrint()
    │   ├─→ 设备预热
    │   ├─→ 开始打印
    │   └─→ 等待完成
    └─→ FDM打印完成
    ↓
阶段2：UV打印
    ├─→ 切换到UV打印头（2秒）
    ├─→ UVPrintProcessor.executePrint()
    │   ├─→ 墨量检查
    │   ├─→ 平台准备
    │   ├─→ 开始打印
    │   ├─→ 等待完成
    │   └─→ 固化
    └─→ UV打印完成
    ↓
完成
```

### 双设备混合打印数据流

```
任务提交 (mode = DualDevice)
    ↓
HybridCoordinator.executeHybridTask()
    ↓
判断模式：DualDevice
    ↓
executeHybridDualDevice()
    ↓
阶段1：FDM打印（FDM设备）
    ├─→ FDMPrintProcessor.executePrint()
    │   ├─→ FDM设备预热
    │   ├─→ 开始打印
    │   └─→ 等待完成
    └─→ FDM打印完成
    ↓
阶段2：平台传输
    ├─→ PlatformTransferSystem.transferToUV()
    │   ├─→ 获取FDM设备平台位置
    │   ├─→ 计算目标位置
    │   ├─→ 执行传输
    │   └─→ 验证位置
    └─→ 平台传输完成
    ↓
阶段3：UV打印（UV设备）
    ├─→ UVPrintProcessor.executePrint()
    │   ├─→ 墨量检查
    │   ├─→ 平台位置调整
    │   ├─→ 开始打印
    │   ├─→ 等待完成
    │   └─→ 固化
    └─→ UV打印完成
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
bool executeHybridSingleDevice(HybridTaskState& state);
bool executeHybridDualDevice(HybridTaskState& state);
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

## 类型定义

### HybridPrintMode

```cpp
enum class HybridPrintMode {
    SingleDevice,   // 单设备混合打印
    DualDevice      // 双设备混合打印
};
```

### HybridParams扩展

```cpp
struct HybridParams {
    // 混合打印模式
    HybridPrintMode mode = HybridPrintMode::SingleDevice;
    
    // 单设备模式
    std::string hybridDeviceId;
    
    // 双设备模式
    std::string fdmDeviceId;
    std::string uvDeviceId;
    bool requiresPlatformTransfer = false;
    
    // 打印参数
    int fdmLayerCount = 0;
    int uvLayerCount = 0;
    int printheadSwitchTimeMs = 2000; // 打印头切换时间
};
```

## 实现优先级建议

### 阶段1：基础架构（已完成）
- ✅ FDM和UV处理器分离
- ✅ 混合打印协调器基础框架
- ✅ 类型定义扩展
- ✅ 平台传输系统接口

### 阶段2：单设备混合打印（优先实现）
- ⏳ 单设备模式流程实现
- ⏳ 打印头切换逻辑（硬件接口）
- ⏳ 测试和验证

**理由**：
- 技术更成熟
- 实现更简单
- 可以快速验证

### 阶段3：双设备混合打印（扩展实现）
- ⏳ 平台传输系统实现（硬件接口）
- ⏳ 双设备模式流程实现
- ⏳ 位置同步和验证
- ⏳ 测试和验证

**理由**：
- 需要额外的硬件支持
- 实现复杂度较高
- 可以作为扩展功能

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

coordinator->executeHybridTask(task);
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

coordinator->executeHybridTask(task);
```

## 总结

### 可行性结论

1. ✅ **两种方案都可行**
2. ✅ **单设备混合打印可行性更高**（推荐优先实现）
3. ✅ **架构已设计完成**，支持两种模式

### 架构特点

- ✅ **模块化设计**：处理器独立，职责清晰
- ✅ **可扩展性强**：支持未来扩展更多模式
- ✅ **配置化**：通过配置选择模式
- ✅ **向后兼容**：不影响现有功能

### 关键设计

1. **模式选择**：根据`HybridPrintMode`自动选择处理流程
2. **处理器复用**：FDM和UV处理器可在多种场景使用
3. **平台传输**：双设备模式需要平台传输系统
4. **打印头切换**：单设备模式需要打印头切换逻辑

所有架构设计已完成，代码框架已就绪，可以开始实现！

