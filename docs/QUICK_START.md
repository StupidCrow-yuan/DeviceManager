# 设备管理系统 - 快速开始指南

## 编译和运行

### 1. 编译项目

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### 2. 运行主服务

```bash
./device_manager
```

或者指定端口：

```bash
./device_manager --port 8080 --ws-port 8081
```

### 3. 运行测试程序

```bash
./test_device_manager
```

测试程序提供交互式菜单，可以单独测试每个模块。

## 模块测试指南

### 测试1：设备发现

**目的**：验证设备发现功能

**步骤**：
1. 运行测试程序
2. 选择菜单项 `1`
3. 观察发现的设备列表

**预期结果**：
- 显示创建的虚拟设备
- 设备信息完整（ID、名称、类型、IP等）

### 测试2：设备管理

**目的**：验证设备注册和连接

**步骤**：
1. 选择菜单项 `2`
2. 观察设备连接过程
3. 查看设备状态

**预期结果**：
- 设备成功连接
- 设备状态从Offline变为Online/Idle

### 测试3：设备状态监控

**目的**：验证设备状态实时监控

**步骤**：
1. 选择菜单项 `3`
2. 观察5秒内的状态变化

**预期结果**：
- 状态实时更新
- 温度、进度等参数变化

### 测试4：任务队列

**目的**：验证任务提交和执行

**步骤**：
1. 选择菜单项 `4`
2. 观察任务提交和执行过程

**预期结果**：
- 任务成功提交
- 任务状态从Pending变为Running
- 任务执行完成

### 测试5：设备绑定

**目的**：验证用户设备绑定功能

**步骤**：
1. 选择菜单项 `5`
2. 查看绑定结果

**预期结果**：
- 绑定成功
- 可以查询用户设备列表

### 测试6：混合打印协调

**目的**：验证混合打印协调功能

**步骤**：
1. 选择菜单项 `6`
2. 观察混合任务执行过程

**预期结果**：
- 混合任务成功提交
- FDM和UV层进度正确更新

### 测试7：虚拟设备功能

**目的**：验证虚拟设备的完整功能

**步骤**：
1. 选择菜单项 `7`
2. 测试温度控制、UV控制等功能

**预期结果**：
- 温度设置生效
- UV设备控制正常

### 运行所有测试

选择菜单项 `8` 可以一次性运行所有测试。

## API测试

### 使用curl测试REST API

```bash
# 获取设备列表
curl http://localhost:8080/api/devices

# 获取设备状态
curl http://localhost:8080/api/device/state?deviceId=test_fdm_001

# 提交打印任务
curl -X POST http://localhost:8080/api/task/submit \
  -H "Content-Type: application/json" \
  -d '{
    "type": "FDM",
    "deviceId": "test_fdm_001",
    "filePath": "/test/model.gcode",
    "fileName": "model.gcode",
    "priority": "Normal"
  }'
```

## 代码结构

```
DeviceManager/
├── include/              # 头文件
│   ├── device/          # 设备相关
│   │   ├── IDevice.h
│   │   ├── VirtualDevice.h
│   │   └── DeviceManager.h
│   ├── discovery/       # 设备发现
│   ├── queue/           # 任务队列
│   ├── coordinator/     # 混合协调
│   ├── binding/         # 设备绑定
│   └── common/          # 通用类型
│
├── src/                 # 源文件
│   └── (对应include目录结构)
│
├── tests/               # 测试程序
│   └── test_device_manager.cpp
│
└── docs/                # 文档
    ├── DEVICE_MANAGER_MODULE.md  # 模块详解
    └── QUICK_START.md            # 本文件
```

## 核心概念

### 设备类型

- **FDM**：3D打印设备
- **UV**：UV打印设备
- **Hybrid**：混合打印设备

### 设备状态

- **Offline**：离线
- **Online**：在线
- **Idle**：空闲
- **Printing**：打印中
- **Paused**：暂停
- **Error**：错误
- **WarmingUp**：预热中

### 任务状态

- **Pending**：等待中
- **Queued**：已排队
- **Running**：运行中
- **Paused**：暂停
- **Completed**：完成
- **Failed**：失败
- **Cancelled**：取消

### 任务优先级

- **Low**：低优先级
- **Normal**：普通优先级
- **High**：高优先级
- **Urgent**：紧急

## 常见问题

### Q: 虚拟设备如何模拟真实设备？

A: 虚拟设备通过以下方式模拟：
- 温度模拟：使用PID控制算法模拟温度变化
- 打印进度：基于G-code解析计算进度
- 墨量消耗：根据打印时间模拟消耗
- 状态变化：模拟真实设备的状态转换

### Q: 如何添加真实设备支持？

A: 参考 `docs/DEVICE_MANAGER_MODULE.md` 中的"模块扩展指南"部分。

### Q: 任务队列如何调度？

A: 使用优先级队列，高优先级任务先执行，同优先级按创建时间排序。

### Q: 混合打印如何协调？

A: 通过`HybridCoordinator`协调FDM和UV设备，按顺序执行打印任务。

## 下一步

1. 阅读 `docs/DEVICE_MANAGER_MODULE.md` 了解每个模块的详细设计
2. 运行测试程序，验证各个模块功能
3. 查看源代码，理解实现细节
4. 根据需要扩展功能

## 参考文档

- [设备管理模块详解](DEVICE_MANAGER_MODULE.md)
- [完整框架设计](../COMPLETE_ARCHITECTURE.md)
- [系统架构](../ARCHITECTURE.md)

