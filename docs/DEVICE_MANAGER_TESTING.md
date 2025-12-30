# 设备管理系统测试指南

## 测试程序说明

`test_device_manager` 是一个独立的测试程序，用于验证设备管理系统的各个模块功能。

## 编译测试程序

```bash
cd build
cmake ..
cmake --build . --target test_device_manager
```

## 运行测试

```bash
./test_device_manager
```

## 测试模块说明

### 1. 设备发现测试

**测试内容**：
- 创建虚拟设备
- 设备发现机制
- 设备信息获取

**验证点**：
- ✅ 设备成功创建
- ✅ 设备信息完整
- ✅ 发现回调触发

### 2. 设备管理测试

**测试内容**：
- 设备注册
- 设备连接
- 设备状态获取

**验证点**：
- ✅ 设备成功注册
- ✅ 设备连接成功
- ✅ 状态正确获取

### 3. 设备状态监控测试

**测试内容**：
- 实时状态监控
- 状态变化检测
- 历史状态记录

**验证点**：
- ✅ 状态实时更新
- ✅ 状态变化正确
- ✅ 历史记录保存

### 4. 任务队列测试

**测试内容**：
- 任务提交
- 任务执行
- 任务状态跟踪

**验证点**：
- ✅ 任务成功提交
- ✅ 任务正确执行
- ✅ 状态正确更新

### 5. 设备绑定测试

**测试内容**：
- 用户设备绑定
- 绑定关系查询
- 绑定管理

**验证点**：
- ✅ 绑定成功
- ✅ 查询正确
- ✅ 管理功能正常

### 6. 混合打印协调测试

**测试内容**：
- 混合任务提交
- FDM/UV协调
- 状态跟踪

**验证点**：
- ✅ 任务成功提交
- ✅ 协调逻辑正确
- ✅ 状态正确更新

### 7. 虚拟设备功能测试

**测试内容**：
- 温度控制
- UV设备控制
- 打印控制

**验证点**：
- ✅ 温度设置生效
- ✅ UV控制正常
- ✅ 打印控制正确

## 测试输出说明

### 颜色编码

- **黄色**：分隔线和标题
- **青色**：信息消息
- **绿色**：成功消息
- **红色**：错误消息

### 输出格式

```
[INFO] 信息消息
[SUCCESS] 成功消息
[ERROR] 错误消息
```

## 交互式菜单

程序提供交互式菜单，可以：

1. **单独测试**：选择1-7测试单个模块
2. **全部测试**：选择8运行所有测试
3. **查看列表**：选择9-10查看设备和任务列表
4. **退出**：选择0退出程序

## 测试数据

### 默认测试设备

- **FDM设备**：`test_fdm_001`
- **UV设备**：`test_uv_001`
- **混合设备**：`test_hybrid_001`

### 测试用户

- **用户ID**：`user_001`

## 常见问题

### Q: 测试程序无法编译？

A: 确保：
1. CMake版本 >= 3.15
2. C++17支持
3. 所有依赖库已安装

### Q: 测试失败？

A: 检查：
1. 设备是否正确创建
2. 设备状态是否正常
3. 任务队列是否启动

### Q: 如何添加自定义测试？

A: 在`test_device_manager.cpp`中添加新的测试函数，并在菜单中添加选项。

## 扩展测试

### 添加性能测试

```cpp
void testPerformance(std::shared_ptr<DeviceManager> deviceManager) {
    auto start = std::chrono::high_resolution_clock::now();
    
    // 执行操作
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "耗时: " << duration.count() << "ms" << std::endl;
}
```

### 添加压力测试

```cpp
void testStress(std::shared_ptr<TaskQueue> taskQueue) {
    // 提交大量任务
    for (int i = 0; i < 1000; ++i) {
        PrintTask task;
        // ... 设置任务
        taskQueue->submitTask(task);
    }
}
```

## 测试报告

运行测试后，可以生成测试报告：

```bash
./test_device_manager > test_report.txt 2>&1
```

## 持续集成

可以将测试程序集成到CI/CD流程中：

```yaml
# .github/workflows/test.yml
- name: Run tests
  run: |
    cd build
    ./test_device_manager
```

## 总结

测试程序提供了完整的模块验证功能，可以：

- ✅ 独立测试每个模块
- ✅ 验证功能正确性
- ✅ 检查状态变化
- ✅ 验证交互流程

通过测试程序，可以快速理解每个模块的工作原理和功能。

