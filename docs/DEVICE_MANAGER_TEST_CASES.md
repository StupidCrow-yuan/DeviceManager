# 设备管理系统测试用例

## 测试用例分类

### 1. 单设备单喷头测试

#### 1.1 纯FDM打印测试

**测试目标**：验证单FDM设备单喷头打印功能

**前置条件**：
- FDM设备已发现并注册
- 设备已连接
- GCODE文件已准备

**测试步骤**：
1. 创建设备发现服务
2. 创建FDM设备（单FDM喷头）
3. 连接设备
4. 获取喷头列表（应只有1个FDM喷头）
5. 提交FDM打印任务
6. 监控打印进度
7. 验证打印完成

**预期结果**：
- 设备成功创建并连接
- 喷头列表包含1个FDM喷头
- 打印任务成功执行
- 打印进度正常更新
- 打印完成后设备状态为Idle

**测试代码**：
```cpp
// 见 test_device_manager_complete.cpp - testFDMProcessor()
```

#### 1.2 纯UV打印测试

**测试目标**：验证单UV设备单喷头打印功能

**前置条件**：
- UV设备已发现并注册
- 设备已连接
- 打印文件已准备

**测试步骤**：
1. 创建UV设备（单UV喷头）
2. 连接设备
3. 获取喷头列表（应只有1个UV喷头）
4. 检查墨量
5. 准备平台
6. 提交UV打印任务
7. 监控打印进度
8. 验证固化完成

**预期结果**：
- 设备成功创建并连接
- 喷头列表包含1个UV喷头
- 墨量检查通过
- 平台准备成功
- 打印任务成功执行
- 固化灯正常开启和关闭

**测试代码**：
```cpp
// 见 test_device_manager_complete.cpp - testUVProcessor()
```

### 2. 单设备多喷头测试

#### 2.1 纯UV多喷头测试（CMYKW五色）

**测试目标**：验证多UV喷头设备的打印功能

**前置条件**：
- 五色UV设备已创建
- 设备已连接
- 多色GCODE文件已准备

**测试步骤**：
1. 创建五色UV设备（5个UV喷头：Cyan, Magenta, Yellow, Black, White）
2. 连接设备
3. 获取喷头列表（应包含5个UV喷头）
4. 测试喷头切换（依次切换到每个喷头）
5. 提交多喷头GCODE任务（包含T0-T4切换指令）
6. 监控打印进度
7. 验证所有喷头都参与了打印

**预期结果**：
- 设备包含5个UV喷头
- 喷头切换成功（每次切换延迟2秒）
- 多喷头GCODE成功执行
- 所有喷头都正确切换和使用

**测试代码**：
```cpp
// 见 test_multi_printhead.cpp - testUV5ColorPrinthead()
```

#### 2.2 纯FDM多喷头测试（双色）

**测试目标**：验证多FDM喷头设备的打印功能

**前置条件**：
- 双色FDM设备已创建
- 设备已连接
- 双色GCODE文件已准备

**测试步骤**：
1. 创建双色FDM设备（2个FDM喷头：Red, Blue）
2. 连接设备
3. 获取喷头列表（应包含2个FDM喷头）
4. 测试喷头切换
5. 提交双色GCODE任务（包含T0-T1切换指令）
6. 监控打印进度和温度
7. 验证双色打印成功

**预期结果**：
- 设备包含2个FDM喷头
- 喷头切换成功
- 温度正常预热
- 双色GCODE成功执行
- 两种颜色都正确打印

**测试代码**：
```cpp
// 见 test_multi_printhead.cpp - testFDM2ColorPrinthead()
```

#### 2.3 Hybrid设备测试（FDM + UV）

**测试目标**：验证Hybrid设备的单喷头和多喷头功能

**前置条件**：
- Hybrid设备已创建
- 设备已连接

**测试步骤**：
1. 创建Hybrid设备（FDM + UV双喷头）
2. 连接设备
3. 获取喷头列表（应包含FDM和UV喷头）
4. 测试单喷头模式（FDM）
5. 测试单喷头模式（UV）
6. 测试混合打印模式（通过HybridCoordinator）
7. 验证喷头自动切换

**预期结果**：
- 设备包含FDM和UV喷头
- 单喷头模式正常工作
- 混合打印模式自动切换喷头
- FDM和UV打印顺序正确

**测试代码**：
```cpp
// 见 test_multi_printhead.cpp - testHybridDevice()
```

#### 2.4 复杂混合组合测试（多FDM + 多UV）

**测试目标**：验证复杂混合设备的打印功能

**前置条件**：
- 复杂混合设备已创建（2个FDM + 5个UV）
- 设备已连接
- 复杂GCODE文件已准备

**测试步骤**：
1. 创建复杂混合设备
2. 连接设备
3. 获取喷头列表（应包含7个喷头：2个FDM + 5个UV）
4. 分类显示FDM和UV喷头组
5. 提交复杂多喷头GCODE任务
6. 监控打印进度
7. 验证所有喷头正确使用

**预期结果**：
- 设备包含多个FDM和多个UV喷头
- 喷头分组正确
- 复杂GCODE成功执行
- 所有喷头按顺序正确切换

**测试代码**：
```cpp
// 见 test_multi_printhead.cpp - testComplexHybridDevice()
```

### 3. 多设备管理测试

#### 3.1 批次管理测试

**测试目标**：验证批次管理功能

**前置条件**：
- 多个设备已创建
- 批次管理器已初始化

**测试步骤**：
1. 创建批次管理器
2. 配置批次参数（最大并发设备数=3，批次间隔=5分钟）
3. 创建批次（包含多个设备和任务）
4. 检查是否可以启动新批次
5. 启动批次
6. 监控批次状态
7. 完成批次
8. 验证批次间隔控制

**预期结果**：
- 批次创建成功
- 批次启动检查正确
- 批次状态正确更新
- 批次间隔控制生效

**测试代码**：
```cpp
// 需要添加到测试程序
void testBatchManagement() {
    auto batchManager = std::make_shared<BatchManager>();
    BatchConfig config;
    config.maxConcurrentDevices = 3;
    config.batchIntervalSeconds = 300;
    batchManager->setConfig(config);
    
    std::vector<std::string> deviceIds = {"device1", "device2", "device3"};
    std::vector<std::string> taskIds = {"task1", "task2", "task3"};
    
    std::string batchId = batchManager->createBatch(deviceIds, taskIds);
    assert(!batchId.empty());
    
    if (batchManager->canStartNewBatch()) {
        bool started = batchManager->startBatch(batchId);
        assert(started);
    }
    
    // 监控批次...
    batchManager->completeBatch(batchId);
}
```

#### 3.2 电源管理测试

**测试目标**：验证电源管理功能

**前置条件**：
- 多个设备已创建
- 电源管理器已初始化

**测试步骤**：
1. 创建电源管理器
2. 设置电源容量（2000W）
3. 配置设备功耗配置
4. 计算设备功耗
5. 检查电源容量
6. 更新设备功耗状态
7. 验证电源过载保护

**预期结果**：
- 功耗计算正确
- 电源容量检查正确
- 电源过载保护生效

**测试代码**：
```cpp
// 需要添加到测试程序
void testPowerManagement() {
    auto powerManager = std::make_shared<PowerManager>();
    powerManager->setPowerCapacity(2000.0);
    
    DevicePowerProfile fdmProfile;
    fdmProfile.bedHeatingPower = 200.0;
    fdmProfile.printingPower = 50.0;
    powerManager->setDevicePowerProfile("fdm_001", fdmProfile);
    
    powerManager->updateDevicePowerState("fdm_001", DevicePowerState::BedHeating);
    double power = powerManager->calculateDevicePower("fdm_001", DevicePowerState::BedHeating);
    assert(power == 200.0);
    
    std::vector<std::string> deviceIds = {"fdm_001", "fdm_002", "fdm_003"};
    bool hasCapacity = powerManager->checkPowerCapacity(deviceIds);
    // 3 * 200 = 600W < 2000W，应该有容量
    assert(hasCapacity);
}
```

### 4. 混合打印测试

#### 4.1 单设备混合打印测试

**测试目标**：验证单设备混合打印功能

**前置条件**：
- Hybrid设备已创建
- 混合任务已准备

**测试步骤**：
1. 创建Hybrid设备
2. 提交混合打印任务（SingleDevice模式）
3. 监控混合任务状态
4. 验证FDM阶段完成
5. 验证喷头切换
6. 验证UV阶段完成
7. 验证固化完成

**预期结果**：
- 混合任务成功提交
- FDM阶段正常执行
- 喷头自动切换（FDM → UV）
- UV阶段正常执行
- 固化正常完成

**测试代码**：
```cpp
// 见 test_device_manager_complete.cpp - testHybridSingleDevice()
```

#### 4.2 双设备混合打印测试

**测试目标**：验证双设备混合打印功能

**前置条件**：
- FDM和UV设备已创建
- 平台传输系统已初始化
- 混合任务已准备

**测试步骤**：
1. 创建FDM和UV设备
2. 提交混合打印任务（DualDevice模式）
3. 监控混合任务状态
4. 验证FDM打印完成
5. 验证平台传输
6. 验证UV打印完成
7. 验证固化完成

**预期结果**：
- 混合任务成功提交
- FDM打印正常执行
- 平台传输成功
- UV打印正常执行
- 固化正常完成

**测试代码**：
```cpp
// 见 test_device_manager_complete.cpp - testHybridDualDevice()
```

### 5. 设备绑定测试

#### 5.1 设备绑定测试

**测试目标**：验证设备绑定功能

**前置条件**：
- 设备已创建
- 设备绑定管理器已初始化

**测试步骤**：
1. 创建设备绑定管理器
2. 绑定设备到用户
3. 获取用户设备列表
4. 获取设备用户列表
5. 解绑设备
6. 验证绑定关系

**预期结果**：
- 设备绑定成功
- 用户设备列表正确
- 设备用户列表正确
- 解绑成功

**测试代码**：
```cpp
// 见 test_device_manager_complete.cpp - testDeviceBinding()
```

### 6. 错误处理测试

#### 6.1 喷头切换失败测试

**测试目标**：验证喷头切换失败的处理

**测试步骤**：
1. 创建设备
2. 尝试切换到不存在的喷头
3. 验证返回错误
4. 尝试切换到不可用的喷头
5. 验证返回错误

**预期结果**：
- 切换到不存在的喷头返回false
- 切换到不可用的喷头返回false
- 错误信息正确

#### 6.2 电源过载测试

**测试目标**：验证电源过载保护

**测试步骤**：
1. 设置电源容量（1000W）
2. 配置多个设备（总功耗>1000W）
3. 尝试启动批次
4. 验证电源容量检查失败
5. 减少设备数量
6. 验证可以启动

**预期结果**：
- 电源过载时批次启动失败
- 减少设备后可以启动

## 测试执行顺序

### 基础测试（必须通过）
1. 单设备单喷头：纯FDM打印
2. 单设备单喷头：纯UV打印
3. 设备发现和管理
4. 任务队列基本功能

### 多喷头测试（核心功能）
5. 纯UV多喷头（CMYKW）
6. 纯FDM多喷头（双色）
7. Hybrid设备（FDM + UV）
8. 复杂混合组合

### 高级功能测试
9. 批次管理
10. 电源管理
11. 单设备混合打印
12. 双设备混合打印

### 集成测试
13. 设备绑定
14. 错误处理
15. 完整工作流

## 测试工具

### 测试程序
- `test_device_manager.cpp` - 基础功能测试
- `test_device_manager_complete.cpp` - 完整功能测试
- `test_multi_printhead.cpp` - 多喷头专项测试

### 运行测试
```bash
# 编译
mkdir build && cd build
cmake ..
cmake --build .

# 运行基础测试
./test_device_manager

# 运行完整测试
./test_device_manager_complete

# 运行多喷头测试
./test_multi_printhead
```

## 测试覆盖率目标

- **单元测试覆盖率**：> 80%
- **集成测试覆盖率**：> 70%
- **场景测试覆盖率**：100%（所有场景）

## 持续集成

建议在CI/CD流程中：
1. 每次提交代码时运行基础测试
2. 每次PR时运行完整测试
3. 每次发布前运行所有测试

