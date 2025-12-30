# 快速开始指南

## 5分钟快速体验

### 1. 编译项目

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### 2. 运行服务

```bash
./device_manager
```

你会看到：
```
========================================
  Device Manager Service
  Version 1.0.0
========================================

[1/6] Initializing device discovery...
Created sample devices:
  - FDM Printer 001 (fdm_printer_001)
  - UV Printer 001 (uv_printer_001)
  - Hybrid Printer 001 (hybrid_printer_001)
[2/6] Initializing device manager...
[3/6] Initializing task queue...
[4/6] Initializing hybrid coordinator...
[5/6] Starting REST API server on port 8080...
[6/6] Starting WebSocket server on port 8081...

========================================
  Device Manager Service Started!
========================================
REST API: http://localhost:8080
WebSocket: ws://localhost:8081
```

### 3. 测试API

打开新的终端窗口：

```bash
# 获取设备列表
curl http://localhost:8080/api/devices

# 获取设备状态
curl "http://localhost:8080/api/device/state?deviceId=fdm_printer_001"
```

### 4. 查看设备状态变化

设备会自动模拟状态变化，你可以通过API实时查询。

## 核心概念理解

### 设备抽象
- **IDevice**: 所有设备的统一接口
- **VirtualDevice**: 虚拟设备模拟器（用于测试）

### 设备发现
- 自动扫描局域网设备（当前为模拟）
- 支持手动添加设备

### 任务队列
- 支持优先级调度
- 自动重试失败任务
- 支持暂停/恢复

### 混合打印
- 协调FDM和UV打印机
- 自动控制平台和固化灯

## 下一步

1. 阅读 [架构文档](docs/ARCHITECTURE.md) 了解系统设计
2. 阅读 [使用指南](docs/USAGE.md) 学习API使用
3. 阅读 [实现细节](docs/IMPLEMENTATION_DETAILS.md) 深入理解代码

## 常见问题

**Q: 如何添加真实设备？**  
A: 实现 `IDevice` 接口，参考 `VirtualDevice` 的实现。

**Q: 如何集成真实的mDNS发现？**  
A: 替换 `DeviceDiscovery::scanMDNS()` 实现，使用 avahi 或 Bonjour。

**Q: 如何扩展API？**  
A: 在 `RestApiServer::registerRoutes()` 中添加新路由。

**Q: 性能如何优化？**  
A: 参考 [实现细节文档](docs/IMPLEMENTATION_DETAILS.md) 中的性能优化建议。

