# Bambu Studio 设备管理对比分析

## Bambu Studio 多设备管理核心思想

参考：[Bambu Studio 多设备管理文档](https://wiki.bambulab.com/zh/software/bambu-studio/multi-device-management)

### 1. 核心设计理念

#### 1.1 统一设备发现与管理
- **自动发现**：通过网络协议（Wi-Fi、以太网）自动发现局域网内的打印机
- **统一管理**：在软件界面中统一查看所有已连接设备的状态
- **远程控制**：支持远程控制和监控

#### 1.2 任务分配与调度
- **多设备任务分配**：支持同时向多台设备发送不同的打印任务
- **实时监控**：实时监控每台设备的打印进度和状态
- **任务状态追踪**：追踪任务发送状态和历史

#### 1.3 批次管理与电源控制
- **批次大小控制**：控制同时可以发送到多少台设备
  - 取决于能够同时加热热床的设备数量
  - 热床加热时打印机功率达到峰值
  - 多台机器同时加热热床时，存在外部供电电源被超负荷的风险
- **批次间隔**：多个打印任务的批次之间的间隔
  - 取决于前一个批次加热热床的时间
  - 一般建议设置为至少五分钟的间隔
  - 一旦前一批次打印机的热床达到工作温度，对外部电源的功率负载变少时，就可以在其他机器上启动新任务
- **设备数量限制**：最多能控制6台设备

#### 1.4 设备状态监控
- **实时状态**：在"Device"页面查看设备状态
- **任务状态**："Task Sending"展示已发送的任务和正在队伍中的任务
- **任务历史**："Task Sent"查看任务历史

### 2. Bambu Studio 设备管理架构特点

```
Bambu Studio 设备管理架构
│
├─→ 设备发现层
│   └─→ 自动发现局域网设备
│
├─→ 设备管理层
│   ├─→ 设备注册与连接
│   ├─→ 设备状态监控
│   └─→ 设备信息管理
│
├─→ 任务调度层
│   ├─→ 任务队列管理
│   ├─→ 批次管理（电源控制）
│   ├─→ 任务分配
│   └─→ 任务状态追踪
│
└─→ 执行层
    ├─→ 单设备任务执行
    └─→ 多设备并行执行
```

## 当前设备管理系统设计

### 1. 当前架构特点

#### 1.1 模块化设计
- ✅ API层作为统一入口
- ✅ 设备发现模块独立
- ✅ 设备管理模块独立
- ✅ 任务队列模块独立
- ✅ 混合打印协调模块独立

#### 1.2 任务调度
- ✅ 支持优先级队列
- ✅ 按设备分组的任务队列
- ✅ 支持单设备多任务
- ✅ 支持多设备任务

#### 1.3 设备管理
- ✅ 设备发现与注册
- ✅ 设备状态监控
- ✅ 设备绑定管理

### 2. 当前系统与Bambu Studio的对比

| 功能 | Bambu Studio | 当前系统 | 状态 |
|------|-------------|---------|------|
| 设备自动发现 | ✅ | ✅ | 已实现 |
| 设备状态监控 | ✅ | ✅ | 已实现 |
| 多设备任务分配 | ✅ | ✅ | 已实现 |
| 任务队列管理 | ✅ | ✅ | 已实现 |
| 批次管理 | ✅ | ❌ | **缺失** |
| 电源管理 | ✅ | ❌ | **缺失** |
| 批次间隔控制 | ✅ | ❌ | **缺失** |
| 设备数量限制 | ✅ (6台) | ❌ | **缺失** |
| 任务历史追踪 | ✅ | ✅ | 已实现 |
| 混合打印支持 | ❌ | ✅ | **优势** |
| 多喷头组合支持 | ❌ | ✅ | **优势** |

## 当前系统的特殊需求

### 1. 单独设备：多喷头组合

**需求描述**：
- 设备中会有多种喷头组合
- 喷头的串联用标准的GCODE工作流处理

**设计要点**：
- 单个设备内部支持多个喷头（FDM喷头、UV喷头等）
- 通过标准GCODE工作流控制喷头切换
- 设备抽象层需要支持多喷头管理

### 2. 多设备管理：中心调度

**需求描述**：
- 批量制造的中心多设备管理
- 多设备做单独任务处理
- 由中心设备统一调度

**设计要点**：
- 中心调度系统统一管理所有设备
- 每个设备独立执行任务
- 中心系统负责任务分配和监控

## 改进建议

### 1. 添加批次管理模块

```cpp
class BatchManager {
public:
    // 批次配置
    struct BatchConfig {
        int maxConcurrentDevices = 3;  // 最大并发设备数（避免电源过载）
        int batchIntervalSeconds = 300; // 批次间隔（5分钟）
        int maxDevices = 6;            // 最大设备数
    };
    
    // 创建批次
    std::string createBatch(const std::vector<std::string>& deviceIds);
    
    // 检查是否可以启动新批次
    bool canStartNewBatch() const;
    
    // 获取当前批次状态
    BatchStatus getBatchStatus(const std::string& batchId) const;
};
```

### 2. 添加电源管理模块

```cpp
class PowerManager {
public:
    // 设备功耗配置
    struct DevicePowerProfile {
        double bedHeatingPower = 200.0;  // 热床加热功率（W）
        double printingPower = 50.0;      // 打印功率（W）
        double idlePower = 10.0;          // 空闲功率（W）
    };
    
    // 检查电源容量
    bool checkPowerCapacity(const std::vector<std::string>& deviceIds) const;
    
    // 计算总功耗
    double calculateTotalPower(const std::vector<std::string>& deviceIds) const;
    
    // 获取设备功耗配置
    DevicePowerProfile getDevicePowerProfile(const std::string& deviceId) const;
};
```

### 3. 增强任务队列支持批次管理

```cpp
class TaskQueue {
    // 添加批次管理
    std::string submitBatch(const std::vector<PrintTask>& tasks);
    
    // 批次调度
    void scheduleBatch(const std::string& batchId);
    
    // 检查批次间隔
    bool canStartNextBatch() const;
};
```

### 4. 多喷头设备支持

```cpp
class IDevice {
    // 多喷头支持
    struct PrintheadInfo {
        std::string printheadId;
        PrintheadType type;  // FDM, UV, etc.
        bool isActive;
    };
    
    // 获取喷头列表
    std::vector<PrintheadInfo> getPrintheads() const;
    
    // 切换喷头
    bool switchPrinthead(const std::string& printheadId);
    
    // 执行多喷头GCODE
    std::future<bool> executeMultiPrintheadGCode(const std::string& gcode);
};
```

## 优化后的架构

```
Device Manager Service
│
├─→ API层（统一入口）
│
├─→ 设备发现模块
│
├─→ 设备管理模块
│   └─→ 支持多喷头设备
│
├─→ 任务队列模块
│   ├─→ 优先级调度
│   └─→ 批次管理（新增）
│
├─→ 批次管理模块（新增）
│   ├─→ 批次创建
│   ├─→ 批次调度
│   └─→ 批次间隔控制
│
├─→ 电源管理模块（新增）
│   ├─→ 功耗计算
│   ├─→ 容量检查
│   └─→ 电源配置
│
├─→ 混合打印协调模块
│
└─→ 设备绑定模块
```

## 总结

### 当前系统的优势

1. ✅ **混合打印支持**：Bambu Studio不支持，当前系统支持
2. ✅ **多喷头组合**：支持单设备多喷头，通过GCODE工作流处理
3. ✅ **模块化设计**：职责清晰，易于扩展
4. ✅ **中心调度**：支持批量制造的中心多设备管理

### 需要改进的地方

1. ❌ **批次管理**：需要添加批次管理模块，控制并发设备数量
2. ❌ **电源管理**：需要添加电源管理，避免电源过载
3. ❌ **批次间隔**：需要添加批次间隔控制
4. ❌ **设备数量限制**：需要添加最大设备数限制

### 设计合理性评估

**当前设计是合理的**，但需要补充以下功能：

1. **批次管理**：参考Bambu Studio的批次管理，添加批次创建、调度和间隔控制
2. **电源管理**：添加电源容量检查和功耗计算
3. **多喷头支持**：在设备抽象层添加多喷头管理接口
4. **中心调度优化**：增强任务分配算法，考虑电源限制和批次间隔

### 下一步行动

1. 实现批次管理模块
2. 实现电源管理模块
3. 增强设备抽象层支持多喷头
4. 优化任务队列支持批次调度
5. 添加设备数量限制配置

