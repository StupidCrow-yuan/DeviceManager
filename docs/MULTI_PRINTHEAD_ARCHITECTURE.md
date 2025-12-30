# 单设备多喷头架构设计

## 概述

单设备多喷头是指一台设备内部包含多个打印喷头，支持多种喷头组合方式。通过标准GCODE工作流处理喷头切换和协调。

## 喷头组合类型

### 1. 纯UV喷头组合

**场景**：一台设备包含多个UV喷头（如CMYKW五色UV喷头）

**特点**：
- 所有喷头都是UV类型
- 用于彩色UV打印
- 通过GCODE中的T命令切换不同颜色的喷头
- 例如：T0=Cyan, T1=Magenta, T2=Yellow, T3=Black, T4=White

**设备类型**：`DeviceType::UV`
**喷头配置**：
```
设备: uv_device_001
├── 喷头0: Cyan (UV, index=0)
├── 喷头1: Magenta (UV, index=1)
├── 喷头2: Yellow (UV, index=2)
├── 喷头3: Black (UV, index=3)
└── 喷头4: White (UV, index=4)
```

### 2. 纯FDM喷头组合

**场景**：一台设备包含多个FDM喷头（如双色FDM打印）

**特点**：
- 所有喷头都是FDM类型
- 用于多色FDM打印
- 通过GCODE中的T命令切换不同颜色的FDM喷头
- 例如：T0=PLA红色, T1=PLA蓝色

**设备类型**：`DeviceType::FDM`
**喷头配置**：
```
设备: fdm_device_001
├── 喷头0: FDM Red (FDM, index=0)
└── 喷头1: FDM Blue (FDM, index=1)
```

### 3. UV喷头和FDM喷头的混合组合

**场景**：一台设备同时包含FDM和UV喷头（Hybrid设备）

**特点**：
- 包含FDM和UV两种类型的喷头
- 用于混合打印（FDM打印结构，UV打印表面）
- 通过GCODE中的T命令切换不同类型的喷头
- 例如：T0=FDM喷头, T1=UV喷头

**设备类型**：`DeviceType::Hybrid`
**喷头配置**：
```
设备: hybrid_device_001
├── 喷头0: FDM Printhead (FDM, index=0)
├── 喷头1: UV Printhead (UV, index=1)
└── 可选：更多FDM或UV喷头
```

### 4. 复杂混合组合

**场景**：一台设备包含多个FDM喷头和多个UV喷头

**特点**：
- 同时包含多个FDM和多个UV喷头
- 支持复杂的混合打印场景
- 例如：双色FDM + 五色UV

**设备类型**：`DeviceType::Hybrid`
**喷头配置**：
```
设备: hybrid_device_002
├── FDM喷头组
│   ├── 喷头0: FDM Red (FDM, index=0)
│   └── 喷头1: FDM Blue (FDM, index=1)
└── UV喷头组
    ├── 喷头2: Cyan (UV, index=2)
    ├── 喷头3: Magenta (UV, index=3)
    ├── 喷头4: Yellow (UV, index=4)
    ├── 喷头5: Black (UV, index=5)
    └── 喷头6: White (UV, index=6)
```

## 架构设计

### 设备抽象层

```
IDevice (设备接口)
    │
    ├─→ getPrintheads()           # 获取所有喷头列表
    ├─→ switchPrinthead()         # 切换喷头
    ├─→ getActivePrinthead()      # 获取当前激活的喷头
    └─→ executeMultiPrintheadGCode() # 执行多喷头GCODE
```

### 喷头管理流程

```
设备初始化
    ↓
initializePrintheads()
    ↓
根据设备类型和配置创建喷头列表
    ├─→ FDM设备 → 创建FDM喷头（单/多）
    ├─→ UV设备 → 创建UV喷头（单/多）
    └─→ Hybrid设备 → 创建FDM+UV喷头组合
    ↓
喷头就绪
```

### 多喷头打印流程

```
提交打印任务
    ↓
判断任务类型
    ├─→ 单喷头任务
    │   └─→ 指定printheadId
    │       └─→ switchPrinthead(printheadId)
    │           └─→ startPrint(filePath)
    │
    └─→ 多喷头任务
        └─→ executeMultiPrintheadGCode(gcode)
            ↓
        解析GCODE
            ↓
        处理T命令（T0, T1, T2...）
            ├─→ T0 → switchPrinthead(printhead_0)
            ├─→ T1 → switchPrinthead(printhead_1)
            └─→ ...
            ↓
        执行打印指令
            ↓
        继续解析下一行
```

## 数据结构

### PrintheadInfo

```cpp
struct PrintheadInfo {
    std::string printheadId;      // 喷头唯一ID
    std::string name;              // 喷头名称（如"Cyan", "FDM Red"）
    PrintheadType type;            // 喷头类型（FDM/UV/Hybrid）
    bool isActive;                 // 是否激活
    bool isAvailable;              // 是否可用
    int index;                     // 喷头索引（用于GCODE中的T命令）
};
```

### 设备喷头配置示例

#### 纯UV五色设备

```cpp
DeviceInfo device;
device.type = DeviceType::UV;
device.deviceId = "uv_5color_001";

// 喷头配置
PrintheadInfo heads[5];
heads[0] = {"uv_5color_001_cyan", "Cyan", PrintheadType::UV, false, true, 0};
heads[1] = {"uv_5color_001_magenta", "Magenta", PrintheadType::UV, false, true, 1};
heads[2] = {"uv_5color_001_yellow", "Yellow", PrintheadType::UV, false, true, 2};
heads[3] = {"uv_5color_001_black", "Black", PrintheadType::UV, false, true, 3};
heads[4] = {"uv_5color_001_white", "White", PrintheadType::UV, true, true, 4};
```

#### 纯FDM双色设备

```cpp
DeviceInfo device;
device.type = DeviceType::FDM;
device.deviceId = "fdm_dual_001";

// 喷头配置
PrintheadInfo heads[2];
heads[0] = {"fdm_dual_001_red", "FDM Red", PrintheadType::FDM, true, true, 0};
heads[1] = {"fdm_dual_001_blue", "FDM Blue", PrintheadType::FDM, false, true, 1};
```

#### Hybrid设备（FDM + UV）

```cpp
DeviceInfo device;
device.type = DeviceType::Hybrid;
device.deviceId = "hybrid_001";

// 喷头配置
PrintheadInfo heads[2];
heads[0] = {"hybrid_001_fdm", "FDM Printhead", PrintheadType::FDM, false, true, 0};
heads[1] = {"hybrid_001_uv", "UV Printhead", PrintheadType::UV, true, true, 1};
```

## GCODE工作流

### 标准GCODE喷头切换指令

```
T0      ; 切换到喷头0
G1 X10 Y10 ; 移动到位置
G1 E5   ; 挤出材料

T1      ; 切换到喷头1
G1 X20 Y20 ; 移动到位置
G1 E5   ; 挤出材料

T0      ; 切换回喷头0
...
```

### 多喷头GCODE示例

#### 纯UV五色打印

```gcode
; 初始化
G28     ; 归零
G1 Z0.2 ; 移动到第一层

; 打印Cyan层
T0      ; 切换到Cyan喷头
G1 X10 Y10 E5
G1 X20 Y10 E5
...

; 打印Magenta层
T1      ; 切换到Magenta喷头
G1 X10 Y20 E5
G1 X20 Y20 E5
...

; 打印Yellow层
T2      ; 切换到Yellow喷头
G1 X10 Y30 E5
G1 X20 Y30 E5
...
```

#### Hybrid设备混合打印

```gcode
; FDM打印阶段
T0      ; 切换到FDM喷头
G28     ; 归零
M104 S210 ; 设置FDM温度210°C
M140 S60  ; 设置热床温度60°C
G1 X10 Y10 E5
G1 X20 Y10 E5
... ; FDM打印指令

; 切换到UV打印
T1      ; 切换到UV喷头
G1 Z0.1 ; 调整高度
G1 X10 Y10 E5
G1 X20 Y10 E5
... ; UV打印指令

; 固化
M106 S255 ; 开启固化灯
G4 P5000  ; 等待5秒
M107      ; 关闭固化灯
```

## 任务类型与喷头选择

### 单喷头任务

```cpp
PrintTask task;
task.type = TaskType::UV;
task.deviceId = "uv_5color_001";
task.printheadId = "uv_5color_001_cyan"; // 指定使用Cyan喷头
task.filePath = "/path/to/cyan_layer.raw";
```

### 多喷头任务（通过GCODE）

```cpp
PrintTask task;
task.type = TaskType::UV;
task.deviceId = "uv_5color_001";
task.useMultiPrinthead = true; // 启用多喷头模式
task.filePath = "/path/to/multi_color.gcode"; // GCODE包含T0, T1, T2等指令
```

### 混合打印任务（Hybrid设备）

```cpp
PrintTask task;
task.type = TaskType::Hybrid;
task.deviceId = "hybrid_001";
task.printMode = PrintMode::Hybrid;
task.hybridParams.mode = HybridPrintMode::SingleDevice;
// HybridCoordinator会自动切换FDM和UV喷头
```

## 喷头切换策略

### 1. 自动切换（通过GCODE）

- GCODE中包含T命令
- 设备自动解析并切换喷头
- 切换延迟：2秒（可配置）

### 2. 手动切换（通过API）

```cpp
device->switchPrinthead("uv_5color_001_cyan");
device->startPrint("/path/to/file.raw");
```

### 3. 协调切换（通过HybridCoordinator）

- HybridCoordinator负责协调FDM和UV喷头的切换
- 根据打印阶段自动切换
- 确保切换顺序和同步

## 状态管理

### 喷头状态

```cpp
struct PrintheadState {
    std::string printheadId;
    bool isActive;          // 是否激活
    bool isAvailable;       // 是否可用
    bool isPrinting;        // 是否正在打印
    double temperature;     // 温度（FDM喷头）
    double inkLevel;        // 墨量（UV喷头）
};
```

### 设备状态扩展

```cpp
struct DeviceState {
    // ... 现有字段 ...
    
    // 多喷头支持
    std::string activePrintheadId;              // 当前激活的喷头ID
    std::map<std::string, PrintheadState> printheadStates; // 所有喷头状态
};
```

## 错误处理

### 喷头切换失败

- 原因：目标喷头不可用
- 处理：返回错误，保持当前喷头
- 通知：通过WebSocket通知用户

### 喷头温度未达到

- 原因：FDM喷头温度未达到目标温度
- 处理：等待温度达到或报错
- 通知：通过状态回调通知

### 墨量不足

- 原因：UV喷头墨量不足
- 处理：暂停打印，通知用户
- 通知：通过WebSocket通知用户

## 性能考虑

### 喷头切换延迟

- 默认延迟：2秒
- 可配置：根据设备类型调整
- 优化：预热下一个喷头，减少切换时间

### 并发控制

- 同一时间只能有一个喷头激活
- 切换时暂停打印
- 确保切换完成后再继续打印

## 总结

单设备多喷头架构支持：

1. ✅ **纯UV喷头组合**：多色UV打印
2. ✅ **纯FDM喷头组合**：多色FDM打印
3. ✅ **UV和FDM混合组合**：Hybrid设备
4. ✅ **复杂混合组合**：多FDM + 多UV

通过标准GCODE工作流处理喷头切换，确保兼容性和可扩展性。

