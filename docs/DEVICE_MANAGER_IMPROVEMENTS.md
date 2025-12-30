# 设备管理系统改进方案

基于Bambu Studio对比分析和当前系统特殊需求，提出以下改进方案。

## 一、批次管理模块

### 1.1 设计目标

- 控制同时加热热床的设备数量，避免电源过载
- 管理批次之间的间隔时间
- 限制最大设备数量

### 1.2 接口设计

```cpp
// include/batch/BatchManager.h
#pragma once

#include "../common/types.h"
#include <memory>
#include <map>
#include <vector>
#include <mutex>
#include <chrono>

namespace DeviceManager {

enum class BatchStatus {
    Pending,      // 等待执行
    Running,      // 正在执行
    Completed,    // 已完成
    Failed        // 失败
};

struct BatchConfig {
    int maxConcurrentDevices = 3;        // 最大并发设备数（默认3台）
    int batchIntervalSeconds = 300;      // 批次间隔（默认5分钟）
    int maxDevices = 6;                  // 最大设备数（默认6台）
    double maxPowerCapacity = 2000.0;    // 最大电源容量（W，默认2000W）
};

struct BatchInfo {
    std::string batchId;
    std::vector<std::string> deviceIds;
    std::vector<std::string> taskIds;
    BatchStatus status;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point startedAt;
    std::chrono::system_clock::time_point completedAt;
};

class BatchManager {
public:
    BatchManager();
    ~BatchManager();
    
    /**
     * @brief 设置批次配置
     */
    void setConfig(const BatchConfig& config);
    
    /**
     * @brief 创建批次
     * @param deviceIds 设备ID列表
     * @param taskIds 任务ID列表
     * @return 批次ID
     */
    std::string createBatch(
        const std::vector<std::string>& deviceIds,
        const std::vector<std::string>& taskIds
    );
    
    /**
     * @brief 检查是否可以启动新批次
     */
    bool canStartNewBatch() const;
    
    /**
     * @brief 启动批次
     */
    bool startBatch(const std::string& batchId);
    
    /**
     * @brief 完成批次
     */
    void completeBatch(const std::string& batchId);
    
    /**
     * @brief 获取批次信息
     */
    BatchInfo getBatchInfo(const std::string& batchId) const;
    
    /**
     * @brief 获取所有批次
     */
    std::vector<BatchInfo> getAllBatches() const;
    
    /**
     * @brief 获取当前运行的批次
     */
    std::vector<BatchInfo> getRunningBatches() const;
    
    /**
     * @brief 检查批次间隔
     */
    bool canStartNextBatch() const;

private:
    BatchConfig m_config;
    mutable std::mutex m_mutex;
    std::map<std::string, BatchInfo> m_batches;
    std::map<std::string, std::chrono::system_clock::time_point> m_batchCompletionTimes;
    
    std::string generateBatchId();
    bool checkDeviceCount(const std::vector<std::string>& deviceIds) const;
    bool checkInterval() const;
};

} // namespace DeviceManager
```

## 二、电源管理模块

### 2.1 设计目标

- 计算设备功耗
- 检查电源容量
- 避免电源过载

### 2.2 接口设计

```cpp
// include/power/PowerManager.h
#pragma once

#include "../common/types.h"
#include <memory>
#include <map>
#include <vector>
#include <mutex>

namespace DeviceManager {

enum class DevicePowerState {
    Idle,         // 空闲
    BedHeating,   // 热床加热中
    Printing      // 打印中
};

struct DevicePowerProfile {
    double bedHeatingPower = 200.0;  // 热床加热功率（W）
    double printingPower = 50.0;     // 打印功率（W）
    double idlePower = 10.0;         // 空闲功率（W）
};

struct PowerCapacity {
    double maxCapacity = 2000.0;     // 最大容量（W）
    double currentLoad = 0.0;        // 当前负载（W）
    double availableCapacity = 2000.0; // 可用容量（W）
};

class PowerManager {
public:
    PowerManager();
    ~PowerManager();
    
    /**
     * @brief 设置设备功耗配置
     */
    void setDevicePowerProfile(
        const std::string& deviceId,
        const DevicePowerProfile& profile
    );
    
    /**
     * @brief 获取设备功耗配置
     */
    DevicePowerProfile getDevicePowerProfile(const std::string& deviceId) const;
    
    /**
     * @brief 设置电源容量
     */
    void setPowerCapacity(double maxCapacity);
    
    /**
     * @brief 获取电源容量信息
     */
    PowerCapacity getPowerCapacity() const;
    
    /**
     * @brief 计算设备当前功耗
     */
    double calculateDevicePower(
        const std::string& deviceId,
        DevicePowerState state
    ) const;
    
    /**
     * @brief 计算总功耗
     */
    double calculateTotalPower(const std::vector<std::string>& deviceIds) const;
    
    /**
     * @brief 检查电源容量
     * @param deviceIds 设备ID列表
     * @return 是否足够
     */
    bool checkPowerCapacity(const std::vector<std::string>& deviceIds) const;
    
    /**
     * @brief 更新设备功耗状态
     */
    void updateDevicePowerState(
        const std::string& deviceId,
        DevicePowerState state
    );
    
    /**
     * @brief 获取可用容量
     */
    double getAvailableCapacity() const;

private:
    mutable std::mutex m_mutex;
    std::map<std::string, DevicePowerProfile> m_deviceProfiles;
    std::map<std::string, DevicePowerState> m_deviceStates;
    double m_maxCapacity = 2000.0;
    
    double calculateCurrentLoad() const;
};

} // namespace DeviceManager
```

## 三、多喷头设备支持

### 3.1 设计目标

- 支持单设备多喷头组合
- 通过标准GCODE工作流处理喷头切换
- 支持FDM、UV等多种喷头类型

### 3.2 接口设计

```cpp
// 在 include/common/types.h 中添加

enum class PrintheadType {
    FDM,      // FDM喷头
    UV,       // UV喷头
    Hybrid    // 混合喷头
};

struct PrintheadInfo {
    std::string printheadId;
    std::string name;
    PrintheadType type;
    bool isActive;
    bool isAvailable;
};

// 在 include/device/IDevice.h 中添加

class IDevice {
public:
    // ... 现有接口 ...
    
    /**
     * @brief 获取喷头列表
     */
    virtual std::vector<PrintheadInfo> getPrintheads() const = 0;
    
    /**
     * @brief 切换喷头
     * @param printheadId 喷头ID
     * @return 是否成功
     */
    virtual bool switchPrinthead(const std::string& printheadId) = 0;
    
    /**
     * @brief 获取当前激活的喷头
     */
    virtual std::string getActivePrinthead() const = 0;
    
    /**
     * @brief 执行多喷头GCODE
     * @param gcode GCODE内容（包含喷头切换指令）
     * @return 打印future
     */
    virtual std::future<bool> executeMultiPrintheadGCode(const std::string& gcode) = 0;
};
```

## 四、任务队列增强

### 4.1 批次任务支持

```cpp
// 在 include/queue/TaskQueue.h 中添加

class TaskQueue {
public:
    // ... 现有接口 ...
    
    /**
     * @brief 提交批次任务
     * @param tasks 任务列表
     * @return 批次ID
     */
    std::string submitBatch(const std::vector<PrintTask>& tasks);
    
    /**
     * @brief 获取批次任务
     */
    std::vector<PrintTask> getBatchTasks(const std::string& batchId) const;
    
    /**
     * @brief 检查是否可以启动新批次
     */
    bool canStartNewBatch() const;
};
```

## 五、集成方案

### 5.1 初始化顺序

```cpp
// src/main.cpp

// 1. 创建设备发现
auto discovery = std::make_shared<DeviceDiscovery>();
discovery->startScanning();

// 2. 创建设备管理器
auto deviceManager = std::make_shared<DeviceManager>(discovery);
deviceManager->initialize();

// 3. 创建电源管理器
auto powerManager = std::make_shared<PowerManager>();
powerManager->setPowerCapacity(2000.0); // 2kW

// 4. 创建批次管理器
auto batchManager = std::make_shared<BatchManager>();
BatchConfig config;
config.maxConcurrentDevices = 3;
config.batchIntervalSeconds = 300;
config.maxDevices = 6;
batchManager->setConfig(config);

// 5. 创建任务队列（集成批次和电源管理）
auto taskQueue = std::make_shared<TaskQueue>();
taskQueue->setBatchManager(batchManager);
taskQueue->setPowerManager(powerManager);
taskQueue->start();

// 6. 创建混合打印协调器
auto hybridCoordinator = std::make_shared<HybridCoordinator>(
    deviceManager, taskQueue
);
```

### 5.2 任务提交流程

```
用户提交任务
    ↓
API层接收请求
    ↓
TaskQueue.submitTask()
    ↓
检查批次管理
    ├─→ 单任务 → 直接入队
    └─→ 批次任务 → BatchManager.createBatch()
        │
        └─→ 检查电源容量
            ├─→ 容量不足 → 等待或拒绝
            └─→ 容量足够
                │
                └─→ 检查批次间隔
                    ├─→ 间隔不足 → 等待
                    └─→ 可以启动
                        │
                        └─→ 创建批次并启动
```

## 六、配置示例

### 6.1 批次配置

```json
{
  "batch": {
    "maxConcurrentDevices": 3,
    "batchIntervalSeconds": 300,
    "maxDevices": 6
  }
}
```

### 6.2 电源配置

```json
{
  "power": {
    "maxCapacity": 2000.0,
    "deviceProfiles": {
      "fdm_device_001": {
        "bedHeatingPower": 200.0,
        "printingPower": 50.0,
        "idlePower": 10.0
      },
      "uv_device_001": {
        "bedHeatingPower": 150.0,
        "printingPower": 80.0,
        "idlePower": 5.0
      }
    }
  }
}
```

## 七、实施优先级

### 高优先级（必须实现）
1. ✅ 批次管理模块
2. ✅ 电源管理模块
3. ✅ 任务队列批次支持

### 中优先级（建议实现）
4. ⚠️ 多喷头设备支持
5. ⚠️ 设备数量限制

### 低优先级（可选）
6. ⚠️ 批次历史记录
7. ⚠️ 电源使用统计

## 八、测试建议

### 8.1 批次管理测试
- 测试批次创建和调度
- 测试批次间隔控制
- 测试最大设备数限制

### 8.2 电源管理测试
- 测试功耗计算
- 测试容量检查
- 测试电源过载保护

### 8.3 多喷头测试
- 测试喷头切换
- 测试多喷头GCODE执行
- 测试喷头状态管理

