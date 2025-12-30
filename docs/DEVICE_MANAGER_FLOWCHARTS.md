# Device Manager Service 流程图

## 设备发现流程

```
开始
  ↓
DeviceDiscovery.startScanning()
  ↓
┌─────────────────────┐
│ 启动扫描线程        │
│ - mDNS扫描          │
│ - USB扫描           │
│ - 定期扫描（5秒）   │
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│ 发现设备            │
│ DeviceInfo          │
└──────────┬──────────┘
           │
           ▼
┌─────────────────────┐
│ 触发发现回调        │
│ onDeviceDiscovered()│
└──────────┬──────────┘
           │
           ▼
DeviceManager.onDeviceDiscovered()
  ↓
创建设备实例
  ├─→ VirtualDevice (虚拟设备)
  └─→ RealDevice (真实设备，待实现)
  ↓
DeviceManager.registerDevice()
  ↓
开始监控
  ↓
设备就绪
```

## 设备连接流程

```
用户请求连接设备
  ↓
DeviceManager.connectDevice(deviceId)
  ↓
获取设备实例
  ├─→ 设备不存在？ → 返回false
  └─→ 设备存在
      ↓
device->connect()
  ↓
┌─────────────────────┐
│ 连接设备            │
│ - 建立通信连接      │
│ - 验证设备身份      │
│ - 初始化设备状态    │
└──────────┬──────────┘
           │
           ▼
连接成功？
  ├─→ 是 → 更新状态为Online
  └─→ 否 → 更新状态为Error
  ↓
开始监控
  ↓
完成
```

## 任务提交和执行流程

```
用户提交任务
  ↓
TaskQueue.submitTask(task)
  ↓
生成任务ID
  ↓
设置任务状态为Pending
  ↓
┌─────────────────────┐
│ 任务入队            │
│ 按优先级排序        │
└──────────┬──────────┘
           │
           ▼
更新状态为Queued
  ↓
TaskQueue执行线程
  ↓
获取下一个任务
  ↓
判断任务类型
  ├─→ FDM任务
  │   └─→ FDMPrintProcessor.executePrint()
  │
  ├─→ UV任务
  │   └─→ UVPrintProcessor.executePrint()
  │
  └─→ Hybrid任务
      └─→ HybridCoordinator.executeHybridTask()
  ↓
更新状态为Running
  ↓
执行打印
  ↓
打印完成？
  ├─→ 是 → 更新状态为Completed
  └─→ 否 → 检查错误
      ├─→ 可重试？ → 更新状态为Failed，重试
      └─→ 不可重试 → 更新状态为Failed
  ↓
WebSocket通知
  ↓
完成
```

## FDM打印流程

```
FDMPrintProcessor.executePrint()
  ↓
检查设备状态
  ├─→ 状态异常？ → 返回false
  └─→ 状态正常
      ↓
确保设备已连接
  ├─→ 未连接？ → 连接设备
  └─→ 已连接
      ↓
预热设备
  ├─→ 检查当前温度
  ├─→ 设置目标温度
  ├─→ 等待温度达到目标
  └─→ 预热完成
      ↓
开始打印
  ├─→ device->startPrint(filePath)
  └─→ 返回future
      ↓
等待打印完成
  ├─→ 监控打印进度
  └─→ 进度达到100%
      ↓
打印完成
```

## UV打印流程

```
UVPrintProcessor.executePrint()
  ↓
检查设备状态
  ├─→ 状态异常？ → 返回false
  └─→ 状态正常
      ↓
确保设备已连接
  ├─→ 未连接？ → 连接设备
  └─→ 已连接
      ↓
检查墨量
  ├─→ 总墨量 < 10%？ → 返回false
  ├─→ 各颜色墨量 < 10%？ → 返回false
  └─→ 墨量充足
      ↓
准备平台
  ├─→ 升起平台到指定高度
  ├─→ 等待平台到位
  └─→ 平台就绪
      ↓
开始打印
  ├─→ device->startPrint(filePath)
  └─→ 返回future
      ↓
等待打印完成
  ├─→ 监控打印进度
  └─→ 进度达到100%
      ↓
激活固化灯
  ├─→ 开启固化灯
  ├─→ 等待固化时间
  └─→ 关闭固化灯
      ↓
打印完成
```

## 单设备混合打印流程

```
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
任务完成
```

## 双设备混合打印流程

```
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
任务完成
```

## 设备状态监控流程

```
DeviceManager.startMonitoring()
  ↓
为每个设备启动监控线程
  ↓
┌─────────────────────┐
│ 监控循环            │
│ while (running) {   │
│   获取设备状态      │
│   检查状态变化      │
│   保存历史记录      │
│   触发回调          │
│   等待1秒           │
│ }                   │
└──────────┬──────────┘
           │
           ▼
状态变化？
  ├─→ 是 → 触发状态回调
  │       ├─→ WebSocket通知
  │       └─→ 保存历史记录
  └─→ 否 → 继续监控
  ↓
继续循环
```

## 任务队列调度流程

```
TaskQueue.start()
  ↓
启动调度线程
  ↓
┌─────────────────────┐
│ 调度循环            │
│ while (running) {    │
│   获取队列顶部任务  │
│   检查设备可用性    │
│   执行任务          │
│   更新任务状态      │
│   等待              │
│ }                   │
└──────────┬──────────┘
           │
           ▼
获取队列顶部任务
  ↓
检查设备可用性
  ├─→ 设备不可用？ → 跳过，等待
  └─→ 设备可用
      ↓
执行任务
  ├─→ 调用任务执行器
  └─→ 执行打印
      ↓
任务完成？
  ├─→ 是 → 更新状态为Completed
  └─→ 否 → 检查错误
      ├─→ 可重试？ → 重试
      └─→ 不可重试 → 更新状态为Failed
  ↓
继续调度
```

## 错误处理流程

```
执行操作
  ↓
操作失败？
  ├─→ 否 → 继续
  └─→ 是
      ↓
┌─────────────────────┐
│ 错误处理            │
│ 1. 记录错误信息     │
│ 2. 更新设备/任务状态│
│ 3. 触发错误回调     │
│ 4. WebSocket通知    │
└──────────┬──────────┘
           │
           ▼
可重试？
  ├─→ 是 → 重试（最多3次）
  └─→ 否 → 标记为失败
  ↓
通知用户
  ↓
完成
```

