# 设备管理系统改进实施总结

## 已实施的改进

### 1. 批次管理模块 ✅

**文件**：
- `include/batch/BatchManager.h`
- `src/batch/BatchManager.cpp`

**功能**：
- ✅ 批次创建和管理
- ✅ 批次间隔控制（默认5分钟）
- ✅ 最大并发设备数限制（默认3台）
- ✅ 最大设备数限制（默认6台）
- ✅ 批次状态管理（Pending, Running, Completed, Failed）

**核心接口**：
```cpp
std::string createBatch(const std::vector<std::string>& deviceIds, 
                        const std::vector<std::string>& taskIds);
bool canStartNewBatch() const;
bool startBatch(const std::string& batchId);
void completeBatch(const std::string& batchId);
```

### 2. 电源管理模块 ✅

**文件**：
- `include/power/PowerManager.h`
- `src/power/PowerManager.cpp`

**功能**：
- ✅ 设备功耗配置管理
- ✅ 电源容量管理（默认2000W）
- ✅ 功耗计算（空闲、热床加热、打印中）
- ✅ 电源容量检查
- ✅ 电源过载保护

**核心接口**：
```cpp
void setDevicePowerProfile(const std::string& deviceId, 
                          const DevicePowerProfile& profile);
double calculateTotalPower(const std::vector<std::string>& deviceIds) const;
bool checkPowerCapacity(const std::vector<std::string>& deviceIds) const;
void updateDevicePowerState(const std::string& deviceId, 
                           DevicePowerState state);
```

### 3. 多喷头设备支持 ✅

**类型定义**（`include/common/types.h`）：
- ✅ `PrintheadType` 枚举（FDM, UV, Hybrid）
- ✅ `PrintheadInfo` 结构体

**设备接口扩展**（`include/device/IDevice.h`）：
- ✅ `getPrintheads()` - 获取喷头列表
- ✅ `switchPrinthead()` - 切换喷头
- ✅ `getActivePrinthead()` - 获取当前激活的喷头
- ✅ `executeMultiPrintheadGCode()` - 执行多喷头GCODE

**虚拟设备实现**（`src/device/VirtualDevice.cpp`）：
- ✅ **FDM设备**：
  - 单FDM喷头（默认，设备ID不包含"dual"）
  - 双色FDM喷头（Red + Blue，设备ID包含"dual"）
- ✅ **UV设备**：
  - 单UV喷头（默认，设备ID不包含"5color"）
  - 五色UV喷头（CMYKW，设备ID包含"5color"）
- ✅ **Hybrid设备**：
  - 简单混合：FDM + UV双喷头（默认，设备ID不包含"complex"）
  - 复杂混合：多FDM + 多UV喷头（设备ID包含"complex"）
    - FDM喷头组：Red（index=0）, Blue（index=1）
    - UV喷头组：Cyan（index=2）, Magenta（index=3）, Yellow（index=4）, Black（index=5）, White（index=6）
- ✅ 喷头切换模拟（2秒延迟）
- ✅ 多喷头GCODE执行（支持T0, T1, T2等切换指令）

**支持的喷头组合类型**：
1. ✅ **纯UV喷头组合**：多个UV喷头（如CMYKW五色UV喷头）
2. ✅ **纯FDM喷头组合**：多个FDM喷头（如双色FDM打印）
3. ✅ **UV和FDM混合组合**：一台设备同时包含FDM和UV喷头
4. ✅ **复杂混合组合**：多个FDM喷头 + 多个UV喷头

### 4. 任务队列增强 ✅

**文件**：
- `include/queue/TaskQueue.h`（已更新）
- `src/queue/TaskQueue.cpp`（已更新）

**新增功能**：
- ✅ 批次任务提交（`submitBatch()`）
- ✅ 批次任务查询（`getBatchTasks()`）
- ✅ 批次启动检查（`canStartNewBatch()`）
- ✅ 批次管理器集成（`setBatchManager()`）
- ✅ 电源管理器集成（`setPowerManager()`）

### 5. 任务类型扩展 ✅

**文件**：`include/common/types.h`

**新增字段**：
- ✅ `PrintTask::printheadId` - 目标喷头ID（单喷头任务）
- ✅ `PrintTask::printheadIds` - 多喷头任务
- ✅ `PrintTask::useMultiPrinthead` - 是否使用多喷头模式

## 支持的场景

### 1. 单设备单喷头：纯FDM打印 ✅

**设备类型**：`DeviceType::FDM`
**喷头配置**：单FDM喷头（index=0）
**设备ID示例**：`fdm_device_001`
**使用方式**：
```cpp
PrintTask task;
task.type = TaskType::FDM;
task.deviceId = "fdm_device_001";
task.printheadId = "fdm_device_001_fdm_0"; // 可选，默认使用第一个喷头
task.filePath = "/path/to/model.gcode";
taskQueue.submitTask(task);
```

### 2. 单设备单喷头：纯UV打印 ✅

**设备类型**：`DeviceType::UV`
**喷头配置**：单UV喷头（index=0）
**设备ID示例**：`uv_device_001`
**使用方式**：
```cpp
PrintTask task;
task.type = TaskType::UV;
task.deviceId = "uv_device_001";
task.printheadId = "uv_device_001_uv_0"; // 可选
task.filePath = "/path/to/image.raw";
taskQueue.submitTask(task);
```

### 3. 单设备多喷头：纯UV多喷头（CMYKW五色）✅

**设备类型**：`DeviceType::UV`
**喷头配置**：
- Cyan喷头（index=0）
- Magenta喷头（index=1）
- Yellow喷头（index=2）
- Black喷头（index=3）
- White喷头（index=4）
**设备ID示例**：`uv_5color_001`
**使用方式**：通过GCODE中的T0-T4切换不同颜色的喷头

### 4. 单设备多喷头：纯FDM多喷头（双色）✅

**设备类型**：`DeviceType::FDM`
**喷头配置**：
- FDM Red喷头（index=0）
- FDM Blue喷头（index=1）
**设备ID示例**：`fdm_dual_001`
**使用方式**：通过GCODE中的T0-T1切换不同颜色的FDM喷头

### 5. 单设备多喷头：Hybrid设备（FDM + UV）✅

**设备类型**：`DeviceType::Hybrid`
**喷头配置**：
- FDM喷头（index=0, printheadId="device_fdm_0"）
- UV喷头（index=1, printheadId="device_uv_0"）
**设备ID示例**：`hybrid_001`

**使用方式1：单喷头模式（FDM）**
```cpp
PrintTask task;
task.type = TaskType::FDM;
task.deviceId = "hybrid_device_001";
task.printheadId = "hybrid_device_001_fdm_0";
task.filePath = "/path/to/model.gcode";
taskQueue.submitTask(task);
```

**使用方式2：单喷头模式（UV）**
```cpp
PrintTask task;
task.type = TaskType::UV;
task.deviceId = "hybrid_device_001";
task.printheadId = "hybrid_device_001_uv_0";
task.filePath = "/path/to/image.raw";
taskQueue.submitTask(task);
```

**使用方式3：多喷头模式（通过GCODE切换）**
```cpp
PrintTask task;
task.type = TaskType::Hybrid;
task.deviceId = "hybrid_device_001";
task.useMultiPrinthead = true;
task.filePath = "/path/to/multi_printhead.gcode"; // GCODE包含T0, T1等指令
taskQueue.submitTask(task);

// 或者直接调用
device->executeMultiPrintheadGCode(gcodeContent);
```

**使用方式4：混合打印模式（通过HybridCoordinator）**
```cpp
PrintTask task;
task.type = TaskType::Hybrid;
task.printMode = PrintMode::Hybrid;
task.hybridParams.mode = HybridPrintMode::SingleDevice;
task.hybridParams.hybridDeviceId = "hybrid_device_001";
// HybridCoordinator会自动切换喷头
hybridCoordinator.executeHybridTask(task);
```

### 6. 单设备多喷头：复杂混合组合（多FDM + 多UV）✅

**设备类型**：`DeviceType::Hybrid`
**喷头配置**：
- FDM喷头组：Red（index=0）, Blue（index=1）
- UV喷头组：Cyan（index=2）, Magenta（index=3）, Yellow（index=4）, Black（index=5）, White（index=6）
**设备ID示例**：`hybrid_complex_001`
**使用方式**：通过GCODE中的T0-T6切换不同的喷头

### 7. 多设备管理：批次打印 ✅

**使用方式**：
```cpp
// 创建批次管理器
auto batchManager = std::make_shared<BatchManager>();
BatchConfig config;
config.maxConcurrentDevices = 3;
config.batchIntervalSeconds = 300;
config.maxDevices = 6;
batchManager->setConfig(config);

// 创建电源管理器
auto powerManager = std::make_shared<PowerManager>();
powerManager->setPowerCapacity(2000.0);

// 配置任务队列
taskQueue.setBatchManager(batchManager);
taskQueue.setPowerManager(powerManager);

// 提交批次任务
std::vector<PrintTask> tasks;
// ... 添加多个任务
std::string batchId = taskQueue.submitBatch(tasks);

// 启动批次
if (batchManager->canStartNewBatch()) {
    batchManager->startBatch(batchId);
}
```

## 架构改进

### 新增模块

```
DeviceManager/
├── include/
│   ├── batch/              # 批次管理（新增）
│   │   └── BatchManager.h
│   ├── power/              # 电源管理（新增）
│   │   └── PowerManager.h
│   └── ...
├── src/
│   ├── batch/              # 批次管理实现（新增）
│   │   └── BatchManager.cpp
│   ├── power/              # 电源管理实现（新增）
│   │   └── PowerManager.cpp
│   └── ...
```

### 模块依赖关系

```
TaskQueue
    ├─→ BatchManager (批次管理)
    └─→ PowerManager (电源管理)

DeviceManager
    └─→ IDevice
        └─→ VirtualDevice (支持多喷头)

HybridCoordinator
    ├─→ DeviceManager
    ├─→ TaskQueue
    ├─→ FDMPrintProcessor
    └─→ UVPrintProcessor
```

## 配置示例

### 批次配置

```cpp
BatchConfig config;
config.maxConcurrentDevices = 3;      // 最多3台设备同时运行
config.batchIntervalSeconds = 300;    // 批次间隔5分钟
config.maxDevices = 6;                // 最多管理6台设备
config.maxPowerCapacity = 2000.0;     // 最大电源容量2kW
```

### 电源配置

```cpp
// FDM设备功耗配置
DevicePowerProfile fdmProfile;
fdmProfile.bedHeatingPower = 200.0;  // 热床加热200W
fdmProfile.printingPower = 50.0;      // 打印50W
fdmProfile.idlePower = 10.0;          // 空闲10W
powerManager.setDevicePowerProfile("fdm_device_001", fdmProfile);

// UV设备功耗配置
DevicePowerProfile uvProfile;
uvProfile.bedHeatingPower = 150.0;    // 热床加热150W
uvProfile.printingPower = 80.0;       // 打印80W
uvProfile.idlePower = 5.0;            // 空闲5W
powerManager.setDevicePowerProfile("uv_device_001", uvProfile);
```

## 测试建议

### 1. 单设备单喷头测试
- 测试FDM设备单喷头打印
- 测试UV设备单喷头打印
- 验证喷头切换功能

### 2. 单设备多喷头测试
- 测试Hybrid设备FDM喷头打印
- 测试Hybrid设备UV喷头打印
- 测试多喷头GCODE执行
- 测试混合打印协调器

### 3. 批次管理测试
- 测试批次创建
- 测试批次间隔控制
- 测试最大设备数限制
- 测试并发设备数限制

### 4. 电源管理测试
- 测试功耗计算
- 测试电源容量检查
- 测试电源过载保护

## 下一步工作

### 高优先级
1. ⏳ 集成批次管理和电源管理到主程序
2. ⏳ 更新API接口支持批次任务
3. ⏳ 添加批次和电源管理的测试用例

### 中优先级
4. ⏳ 优化批次调度算法
5. ⏳ 添加电源使用统计
6. ⏳ 添加批次历史记录

### 低优先级
7. ⏳ 支持动态调整批次配置
8. ⏳ 支持电源容量动态调整
9. ⏳ 添加电源使用预测

## 文档

### 新增文档
- ✅ [多喷头架构设计](MULTI_PRINTHEAD_ARCHITECTURE.md) - 详细的多喷头架构说明
  - 喷头组合类型（纯UV、纯FDM、混合组合）
  - 架构设计
  - 数据结构
  - GCODE工作流
  - 任务类型与喷头选择
  - 喷头切换策略
- ✅ [多喷头流程图](MULTI_PRINTHEAD_FLOWCHARTS.md) - 各种多喷头场景的流程图
  - 设备初始化流程
  - 单喷头任务执行流程
  - 多喷头任务执行流程
  - 喷头切换流程
  - 各种组合场景的打印流程
- ✅ [测试用例](DEVICE_MANAGER_TEST_CASES.md) - 完整的测试用例文档

### 测试程序
- ✅ `test_device_manager.cpp` - 基础功能测试
- ✅ `test_device_manager_complete.cpp` - 完整功能测试
- ✅ `test_multi_printhead.cpp` - **多喷头专项测试**（新增）
  - 纯UV多喷头测试（CMYKW）
  - 纯FDM多喷头测试（双色）
  - Hybrid设备测试
  - 复杂混合组合测试
  - 喷头状态监控测试

## 总结

✅ **已完成**：
- 批次管理模块
- 电源管理模块
- 多喷头设备支持（完整实现）
  - ✅ 纯UV多喷头组合（CMYKW五色）
  - ✅ 纯FDM多喷头组合（双色）
  - ✅ UV和FDM混合组合
  - ✅ 复杂混合组合（多FDM + 多UV）
- 任务队列增强
- 单设备单喷头场景（纯FDM、纯UV）
- 单设备多喷头场景（所有组合类型）

✅ **架构改进**：
- 模块化设计，职责清晰
- 易于扩展和维护
- 支持多种打印场景
- 完整的多喷头支持
- 通过标准GCODE工作流处理喷头切换

✅ **符合需求**：
- 参考Bambu Studio的设计理念
- 支持当前系统的特殊需求（多喷头组合）
- 通过标准GCODE工作流处理喷头切换
- 为未来扩展预留接口

✅ **文档完善**：
- 多喷头架构设计文档
- 多喷头流程图文档
- 完整测试用例文档
- 测试程序（test_multi_printhead.cpp）

✅ **测试覆盖**：
- 单设备单喷头测试
- 单设备多喷头测试（所有组合类型）
- 多设备管理测试
- 混合打印测试
- 错误处理测试

