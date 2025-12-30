# MCP Server架构设计

## 问题3：是否需要单独的MCP Server进程？

**答案：推荐使用独立的MCP Server进程，但也可以集成到设备管理系统中。**

## MCP (Model Context Protocol) 简介

MCP是用于AI Agent与外部系统通信的协议，允许AI Agent：
- 调用外部工具
- 访问外部数据
- 控制外部设备

## 架构方案对比

### 方案1：独立MCP Server进程（推荐）

```
┌─────────────────────────────────────────┐
│         AI Agent                        │
│  (混元模型、其他AI服务)                  │
└──────────────┬──────────────────────────┘
               │ MCP Protocol
               ▼
┌─────────────────────────────────────────┐
│      MCP Server (独立进程)               │
│  ┌────────────────────────────────────┐ │
│  │  MCP Protocol Handler              │ │
│  │  - 接收AI Agent请求                │ │
│  │  - 解析MCP命令                     │ │
│  │  - 路由到对应服务                 │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  服务适配器                        │ │
│  │  - Device Adapter                 │ │
│  │  - File Adapter                   │ │
│  │  - Other Adapters                 │ │
│  └────────────────────────────────────┘ │
└──────────────┬──────────────────────────┘
               │
    ┌──────────┼──────────┐
    │          │          │
    ▼          ▼          ▼
┌─────────┐ ┌─────────┐ ┌─────────┐
│ Device  │ │  File   │ │  Other  │
│ Manager │ │ System  │ │Services │
└─────────┘ └─────────┘ └─────────┘
```

#### 优点 ✅

1. **职责清晰**
   - MCP Server专门处理MCP协议
   - 设备管理系统专注于设备管理
   - 各司其职，便于维护

2. **解耦合**
   - AI Agent与设备管理系统解耦
   - 可以独立更新MCP Server
   - 可以支持多个AI Agent

3. **扩展性强**
   - 可以轻松添加新的适配器
   - 可以支持多种设备类型
   - 可以支持其他服务

4. **安全性**
   - MCP Server可以作为安全边界
   - 可以控制AI Agent的访问权限
   - 可以记录所有操作

#### 缺点 ❌

1. **额外进程**
   - 需要管理额外进程
   - 进程间通信开销

2. **复杂度**
   - 需要实现MCP协议
   - 需要实现适配器层

### 方案2：MCP集成到设备管理系统

```
┌─────────────────────────────────────────┐
│         AI Agent                        │
│  (混元模型、其他AI服务)                  │
└──────────────┬──────────────────────────┘
               │ MCP Protocol
               ▼
┌─────────────────────────────────────────┐
│    Device Manager Service                │
│  ┌────────────────────────────────────┐ │
│  │  MCP Protocol Handler              │ │
│  │  (集成在Device Manager中)           │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  设备管理功能                      │ │
│  │  - 设备发现                        │ │
│  │  - 任务队列                        │ │
│  │  - 状态监控                        │ │
│  └────────────────────────────────────┘ │
└─────────────────────────────────────────┘
```

#### 优点 ✅

1. **简化架构**
   - 减少进程数量
   - 减少进程间通信

2. **性能**
   - 无进程间通信开销
   - 直接调用设备管理功能

#### 缺点 ❌

1. **耦合度高**
   - MCP与设备管理耦合
   - 难以独立更新

2. **扩展性差**
   - 难以支持其他服务
   - 难以支持多个AI Agent

## 推荐方案：独立MCP Server

### 架构设计

```
┌─────────────────────────────────────────┐
│         AI Agent Service                 │
│  - 混元模型API                           │
│  - 其他AI服务                            │
└──────────────┬──────────────────────────┘
               │ MCP Protocol (HTTP/gRPC)
               ▼
┌─────────────────────────────────────────┐
│      MCP Server (独立进程)               │
│  ┌────────────────────────────────────┐ │
│  │  MCP Protocol Server               │ │
│  │  - 接收MCP请求                     │ │
│  │  - 解析MCP命令                     │ │
│  │  - 路由到适配器                    │ │
│  └────────────────────────────────────┘ │
│  ┌────────────────────────────────────┐ │
│  │  适配器层                          │ │
│  │  ┌──────────┐  ┌──────────┐       │ │
│  │  │ Device   │  │  File    │       │ │
│  │  │ Adapter  │  │ Adapter  │       │ │
│  │  └──────────┘  └──────────┘       │ │
│  └────────────────────────────────────┘ │
└──────────────┬──────────────────────────┘
               │
    ┌──────────┼──────────┐
    │          │          │
    ▼          ▼          ▼
┌─────────┐ ┌─────────┐ ┌─────────┐
│ Device  │ │  File   │ │  Other  │
│ Manager │ │ System  │ │Services │
└─────────┘ └─────────┘ └─────────┘
```

### MCP Server实现

#### 1. MCP协议处理

```cpp
// include/mcp/MCPServer.h
namespace MCP {

class MCPServer {
public:
    MCPServer();
    ~MCPServer();
    
    // 启动MCP服务器
    bool start(int port = 8082);
    void stop();
    
    // 注册工具
    void registerTool(const std::string& name, 
                     std::function<MCPResponse(const MCPRequest&)> handler);
    
private:
    // MCP协议处理
    MCPResponse handleRequest(const MCPRequest& request);
    
    // 工具注册表
    std::map<std::string, std::function<MCPResponse(const MCPRequest&)>> m_tools;
};

} // namespace MCP
```

#### 2. 设备适配器

```cpp
// include/mcp/adapters/DeviceAdapter.h
class DeviceAdapter {
public:
    // MCP工具：获取设备列表
    MCPResponse listDevices(const MCPRequest& request);
    
    // MCP工具：获取设备状态
    MCPResponse getDeviceStatus(const MCPRequest& request);
    
    // MCP工具：开始打印
    MCPResponse startPrint(const MCPRequest& request);
    
    // MCP工具：暂停打印
    MCPResponse pausePrint(const MCPRequest& request);
    
    // MCP工具：取消打印
    MCPResponse cancelPrint(const MCPRequest& request);
    
private:
    std::shared_ptr<DeviceManagerClient> m_deviceManager;
};
```

#### 3. MCP Server实现

```cpp
// src/mcp/MCPServer.cpp
MCPServer::MCPServer() {
    // 创建设备适配器
    auto deviceAdapter = std::make_shared<DeviceAdapter>();
    deviceAdapter->setDeviceManager(m_deviceManager);
    
    // 注册设备相关工具
    registerTool("list_devices", 
        [deviceAdapter](const MCPRequest& req) {
            return deviceAdapter->listDevices(req);
        });
    
    registerTool("get_device_status",
        [deviceAdapter](const MCPRequest& req) {
            return deviceAdapter->getDeviceStatus(req);
        });
    
    registerTool("start_print",
        [deviceAdapter](const MCPRequest& req) {
            return deviceAdapter->startPrint(req);
        });
    
    registerTool("pause_print",
        [deviceAdapter](const MCPRequest& req) {
            return deviceAdapter->pausePrint(req);
        });
    
    registerTool("cancel_print",
        [deviceAdapter](const MCPRequest& req) {
            return deviceAdapter->cancelPrint(req);
        });
}

MCPResponse MCPServer::handleRequest(const MCPRequest& request) {
    // 解析MCP请求
    std::string toolName = request.tool;
    
    // 查找工具
    auto it = m_tools.find(toolName);
    if (it == m_tools.end()) {
        return MCPResponse::error("Tool not found: " + toolName);
    }
    
    // 调用工具
    try {
        return it->second(request);
    } catch (const std::exception& e) {
        return MCPResponse::error("Tool execution failed: " + std::string(e.what()));
    }
}
```

### MCP协议示例

#### AI Agent请求

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "tools/call",
  "params": {
    "name": "start_print",
    "arguments": {
      "deviceId": "fdm_printer_001",
      "filePath": "/path/to/model.gcode"
    }
  }
}
```

#### MCP Server响应

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "success": true,
    "taskId": "task_20231201120000_123",
    "message": "Print task started"
  }
}
```

### 设备控制流程

```
AI Agent
  ↓ MCP请求: start_print
MCP Server
  ↓ 解析请求，调用Device Adapter
Device Adapter
  ↓ HTTP请求
Device Manager Service
  ↓ 执行打印
Physical Device
  ↓ 状态更新
Device Manager Service
  ↓ WebSocket通知
MCP Server
  ↓ MCP响应
AI Agent
```

## 安全考虑

### 1. 权限控制

```cpp
class MCPSecurityManager {
public:
    // 检查AI Agent权限
    bool checkPermission(const std::string& agentId, 
                        const std::string& tool);
    
    // 记录操作日志
    void logOperation(const std::string& agentId,
                     const std::string& tool,
                     const MCPRequest& request);
};
```

### 2. 操作限制

```cpp
class MCPRateLimiter {
public:
    // 限制调用频率
    bool checkRateLimit(const std::string& agentId);
    
    // 限制并发操作
    bool checkConcurrency(const std::string& agentId);
};
```

## 扩展性

### 添加新工具

```cpp
// 在MCP Server中注册新工具
mcpServer->registerTool("custom_tool",
    [](const MCPRequest& req) {
        // 实现工具逻辑
        return MCPResponse::success(result);
    });
```

### 添加新适配器

```cpp
// 创建新适配器
class CustomAdapter {
public:
    MCPResponse customTool(const MCPRequest& request);
};

// 注册适配器
auto adapter = std::make_shared<CustomAdapter>();
mcpServer->registerTool("custom_tool",
    [adapter](const MCPRequest& req) {
        return adapter->customTool(req);
    });
```

## 部署方案

### 开发环境

```bash
# 启动MCP Server
./mcp_server --port 8082

# 启动Device Manager
./device_manager --port 8080

# 启动AI Agent
./ai_agent --mcp-server http://localhost:8082
```

### 生产环境

```bash
# 作为系统服务运行
systemctl start mcp-server
systemctl start device-manager
systemctl start ai-agent
```

## 总结

### 推荐方案：独立MCP Server进程

**理由**：
1. ✅ **职责清晰**：MCP Server专门处理MCP协议
2. ✅ **解耦合**：AI Agent与设备管理系统解耦
3. ✅ **扩展性强**：可以轻松添加新工具和适配器
4. ✅ **安全性好**：可以作为安全边界
5. ✅ **支持多AI Agent**：可以同时支持多个AI服务

**架构**：
```
AI Agent → MCP Server → Device Manager
```

**关键点**：
- MCP Server作为中间层
- 通过适配器连接各种服务
- 支持权限控制和操作日志
- 易于扩展和维护

