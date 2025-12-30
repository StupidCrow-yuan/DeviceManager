# 单设备多喷头流程图

## 设备初始化流程（多喷头）

```
设备发现
    ↓
创建设备实例
    ↓
initializePrintheads()
    ↓
判断设备类型
    ├─→ FDM设备
    │   └─→ 创建FDM喷头列表
    │       ├─→ 单FDM喷头（默认）
    │       └─→ 多FDM喷头（根据配置）
    │
    ├─→ UV设备
    │   └─→ 创建UV喷头列表
    │       ├─→ 单UV喷头（默认）
    │       └─→ 多UV喷头（CMYKW等）
    │
    └─→ Hybrid设备
        └─→ 创建混合喷头列表
            ├─→ FDM喷头（一个或多个）
            └─→ UV喷头（一个或多个）
    ↓
设置默认激活喷头
    ↓
喷头就绪
```

## 单喷头任务执行流程

```
提交单喷头任务
    ↓
TaskQueue.submitTask()
    ↓
检查任务参数
    ├─→ 指定了printheadId？
    │   └─→ 是 → 验证喷头是否存在
    │       ├─→ 不存在 → 返回错误
    │       └─→ 存在 → 继续
    │
    └─→ 未指定printheadId
        └─→ 使用设备默认喷头
    ↓
任务入队
    ↓
TaskQueue调度执行
    ↓
获取设备实例
    ↓
切换喷头（如果需要）
    ├─→ 当前喷头 = 目标喷头？
    │   └─→ 是 → 跳过切换
    │   └─→ 否 → switchPrinthead(printheadId)
    │       ├─→ 切换成功 → 继续
    │       └─→ 切换失败 → 返回错误
    ↓
开始打印
    ├─→ device->startPrint(filePath)
    └─→ 等待完成
    ↓
打印完成
```

## 多喷头任务执行流程（GCODE）

```
提交多喷头任务
    ↓
TaskQueue.submitTask()
    ├─→ useMultiPrinthead = true
    └─→ filePath = multi_printhead.gcode
    ↓
任务入队
    ↓
TaskQueue调度执行
    ↓
获取设备实例
    ↓
executeMultiPrintheadGCode(gcode)
    ↓
解析GCODE文件
    ↓
逐行处理GCODE
    │
    ├─→ 遇到T命令（T0, T1, T2...）
    │   └─→ 提取工具索引
    │       └─→ 查找对应喷头
    │           ├─→ 喷头不存在 → 跳过或报错
    │           └─→ 喷头存在
    │               └─→ switchPrinthead(printheadId)
    │                   ├─→ 切换成功 → 继续
    │                   └─→ 切换失败 → 暂停或报错
    │
    ├─→ 遇到打印指令（G1, G0等）
    │   └─→ 使用当前激活的喷头执行
    │
    └─→ 遇到其他指令
        └─→ 正常处理
    ↓
继续解析下一行
    ↓
GCODE处理完成？
    ├─→ 否 → 继续解析
    └─→ 是 → 打印完成
```

## 喷头切换流程

```
switchPrinthead(printheadId)
    ↓
查找目标喷头
    ├─→ 喷头不存在 → 返回false
    └─→ 喷头存在
        ↓
    检查喷头状态
        ├─→ isAvailable = false？
        │   └─→ 是 → 返回false
        │   └─→ 否 → 继续
        ↓
    检查当前状态
        ├─→ 正在打印？
        │   └─→ 是 → 暂停打印（可选）
        │   └─→ 否 → 继续
        ↓
    执行切换
        ├─→ 停用当前喷头
        │   └─→ currentPrinthead.isActive = false
        │
        └─→ 激活目标喷头
            └─→ targetPrinthead.isActive = true
            └─→ m_activePrintheadId = printheadId
        ↓
    等待切换完成
        └─→ 延迟2秒（模拟物理切换）
        ↓
    切换完成
        ├─→ 更新设备状态
        └─→ 通知状态变化
        ↓
    返回成功
```

## 纯UV多喷头打印流程（CMYKW）

```
提交CMYKW打印任务
    ↓
TaskQueue.submitTask()
    ├─→ type = TaskType::UV
    ├─→ deviceId = "uv_5color_001"
    └─→ useMultiPrinthead = true
    ↓
executeMultiPrintheadGCode(gcode)
    ↓
解析GCODE
    ↓
处理Cyan层
    ├─→ T0 → switchPrinthead("uv_5color_001_cyan")
    ├─→ 等待切换完成（2秒）
    └─→ 执行Cyan打印指令
    ↓
处理Magenta层
    ├─→ T1 → switchPrinthead("uv_5color_001_magenta")
    ├─→ 等待切换完成（2秒）
    └─→ 执行Magenta打印指令
    ↓
处理Yellow层
    ├─→ T2 → switchPrinthead("uv_5color_001_yellow")
    ├─→ 等待切换完成（2秒）
    └─→ 执行Yellow打印指令
    ↓
处理Black层
    ├─→ T3 → switchPrinthead("uv_5color_001_black")
    ├─→ 等待切换完成（2秒）
    └─→ 执行Black打印指令
    ↓
处理White层
    ├─→ T4 → switchPrinthead("uv_5color_001_white")
    ├─→ 等待切换完成（2秒）
    └─→ 执行White打印指令
    ↓
固化
    ├─→ 开启固化灯
    ├─→ 等待固化时间
    └─→ 关闭固化灯
    ↓
打印完成
```

## 纯FDM多喷头打印流程（双色）

```
提交双色FDM打印任务
    ↓
TaskQueue.submitTask()
    ├─→ type = TaskType::FDM
    ├─→ deviceId = "fdm_dual_001"
    └─→ useMultiPrinthead = true
    ↓
executeMultiPrintheadGCode(gcode)
    ↓
解析GCODE
    ↓
预热FDM喷头
    ├─→ 预热喷头0（Red）
    └─→ 预热喷头1（Blue）
    ↓
处理Red层
    ├─→ T0 → switchPrinthead("fdm_dual_001_red")
    ├─→ 等待切换完成（2秒）
    ├─→ 等待温度达到（如果需要）
    └─→ 执行Red打印指令
    ↓
处理Blue层
    ├─→ T1 → switchPrinthead("fdm_dual_001_blue")
    ├─→ 等待切换完成（2秒）
    ├─→ 等待温度达到（如果需要）
    └─→ 执行Blue打印指令
    ↓
继续交替打印
    ├─→ T0 → Red
    ├─→ T1 → Blue
    └─→ ...
    ↓
打印完成
```

## Hybrid设备混合打印流程（FDM + UV）

```
提交Hybrid打印任务
    ↓
HybridCoordinator.executeHybridTask()
    ↓
判断模式：SingleDevice
    ↓
executeHybridSingleDevice()
    ↓
阶段1：FDM打印
    ├─→ 切换到FDM喷头
    │   └─→ switchPrinthead("hybrid_001_fdm")
    │       └─→ 等待切换完成（2秒）
    │
    ├─→ FDMPrintProcessor.executePrint()
    │   ├─→ 预热FDM喷头
    │   ├─→ 开始FDM打印
    │   └─→ 等待完成
    │
    └─→ FDM打印完成
    ↓
阶段2：切换到UV喷头
    ├─→ switchPrinthead("hybrid_001_uv")
    └─→ 等待切换完成（2秒）
    ↓
阶段3：UV打印
    ├─→ UVPrintProcessor.executePrint()
    │   ├─→ 检查墨量
    │   ├─→ 准备平台
    │   ├─→ 开始UV打印
    │   └─→ 等待完成
    │
    └─→ UV打印完成
    ↓
阶段4：固化
    ├─→ 开启固化灯
    ├─→ 等待固化时间
    └─→ 关闭固化灯
    ↓
任务完成
```

## 复杂混合组合打印流程（多FDM + 多UV）

```
提交复杂混合打印任务
    ↓
HybridCoordinator.executeHybridTask()
    ↓
判断模式：SingleDevice（复杂组合）
    ↓
executeHybridSingleDevice()
    ↓
阶段1：多FDM打印
    ├─→ 使用FDM喷头组
    │   ├─→ T0 → FDM Red
    │   ├─→ T1 → FDM Blue
    │   └─→ 交替打印
    │
    └─→ FDM打印完成
    ↓
阶段2：切换到UV喷头组
    ├─→ switchPrinthead("hybrid_002_cyan")
    └─→ 等待切换完成
    ↓
阶段3：多UV打印
    ├─→ 使用UV喷头组
    │   ├─→ T2 → Cyan
    │   ├─→ T3 → Magenta
    │   ├─→ T4 → Yellow
    │   ├─→ T5 → Black
    │   └─→ T6 → White
    │
    └─→ UV打印完成
    ↓
阶段4：固化
    └─→ 开启固化灯并等待
    ↓
任务完成
```

## 喷头状态监控流程

```
设备监控线程
    ↓
定期检查（每秒）
    ↓
遍历所有喷头
    │
    ├─→ FDM喷头
    │   └─→ 检查温度
    │       ├─→ 温度异常 → 触发错误
    │       └─→ 温度正常 → 继续
    │
    ├─→ UV喷头
    │   └─→ 检查墨量
    │       ├─→ 墨量不足 → 触发警告
    │       └─→ 墨量正常 → 继续
    │
    └─→ 检查喷头可用性
        ├─→ 不可用 → 标记并通知
        └─→ 可用 → 继续
    ↓
更新设备状态
    ↓
触发状态回调
    ↓
继续监控
```

## 错误处理流程

```
打印过程中发生错误
    ↓
判断错误类型
    ├─→ 喷头切换失败
    │   └─→ 原因：目标喷头不可用
    │       └─→ 处理：暂停打印，通知用户
    │
    ├─→ 温度未达到
    │   └─→ 原因：FDM喷头温度未达到目标
    │       └─→ 处理：等待或报错
    │
    ├─→ 墨量不足
    │   └─→ 原因：UV喷头墨量不足
    │       └─→ 处理：暂停打印，通知用户
    │
    └─→ 其他错误
        └─→ 处理：根据错误类型处理
    ↓
更新任务状态
    ├─→ 可重试？ → 标记为Failed，等待重试
    └─→ 不可重试 → 标记为Failed，通知用户
    ↓
WebSocket通知
    └─→ 发送错误信息
```

## 总结

多喷头流程图涵盖了：

1. ✅ **设备初始化**：根据设备类型创建喷头列表
2. ✅ **单喷头任务**：指定喷头执行打印
3. ✅ **多喷头任务**：通过GCODE自动切换喷头
4. ✅ **纯UV多喷头**：CMYKW五色打印流程
5. ✅ **纯FDM多喷头**：双色FDM打印流程
6. ✅ **Hybrid混合**：FDM+UV混合打印流程
7. ✅ **复杂组合**：多FDM+多UV打印流程
8. ✅ **状态监控**：喷头状态实时监控
9. ✅ **错误处理**：各种错误情况的处理

