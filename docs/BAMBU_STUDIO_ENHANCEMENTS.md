# 基于BambuStudio的设备管理系统增强

本文档说明基于BambuStudio设计对DeviceManager工程进行的增强和完善。

## 1. 增强概述

参考BambuStudio的设备管理系统架构，对DeviceManager进行了以下增强：

### 1.1 新增功能模块

1. **网络通信层 (NetworkAgent)**
   - MQTT通信支持（云服务）
   - HTTP/HTTPS通信支持（REST API）
   - SSDP通信支持（本地设备发现）
   - WebSocket通信支持（实时数据）

2. **设备对象 (MachineObject)**
   - 完整的设备对象表示
   - 设备子系统管理
   - 设备状态更新机制
   - 设备控制命令接口

3. **设备管理器增强**
   - 本地设备和用户设备区分
   - 设备订阅管理
   - 设备刷新机制
   - 设备选择管理

4. **类型定义增强**
   - 连接方式枚举（LAN/Cloud/USB/Hybrid）
   - 绑定状态枚举
   - 设备信息扩展（访问码、连接类型等）
   - 设备状态扩展（腔室温度、风扇速度等）

## 2. 新增文件清单

### 2.1 头文件

| 文件路径 | 说明 |
|---------|------|
| `include/network/NetworkAgent.h` | 网络通信代理头文件 |
| `include/device/MachineObject.h` | 设备对象头文件 |

### 2.2 实现文件

| 文件路径 | 说明 |
|---------|------|
| `src/network/NetworkAgent.cpp` | 网络通信代理实现（基础框架） |

### 2.3 修改的文件

| 文件路径 | 修改内容 |
|---------|---------|
| `include/common/types.h` | 添加连接方式、绑定状态等枚举和结构体扩展 |
| `include/device/DeviceManager.h` | 添加本地/用户设备管理、设备刷新器等 |

## 3. 核心设计说明

### 3.1 网络通信层 (NetworkAgent)

**设计参考**: BambuStudio的`NetworkAgent`类

**主要功能**:
- 云服务器连接（MQTT）
- 本地打印机连接（MQTT over LAN/WebSocket）
- 消息发送和接收
- 设备订阅管理
- HTTP API调用

**关键接口**:
```cpp
// 连接管理
bool connectServer();
bool connectPrinter(const std::string& devId, const std::string& devIp, ...);

// 消息发送
bool sendMessage(const std::string& devId, const std::string& jsonStr, ...);

// 订阅管理
bool addSubscribe(const std::vector<std::string>& devList);
bool delSubscribe(const std::vector<std::string>& devList);

// 回调设置
void setOnMessageCallback(OnMessageFn callback);
```

### 3.2 设备对象 (MachineObject)

**设计参考**: BambuStudio的`MachineObject`类

**主要功能**:
- 设备信息管理
- 设备状态更新
- 设备控制命令
- 设备子系统管理

**关键接口**:
```cpp
// 设备信息
DeviceInfo getInfo() const;
std::string getDeviceId() const;

// 连接管理
bool isLanModePrinter() const;
bool isCloudModePrinter() const;
std::string getAccessCode() const;

// 状态更新
void update(const std::string& jsonStr);
DeviceState getState() const;

// 控制命令
bool commandBedTemperature(double temperature);
bool commandNozzleTemperature(double temperature);
bool commandStartPrint(const std::string& filePath);
```

### 3.3 设备管理器增强

**设计参考**: BambuStudio的`DeviceManager`类

**新增功能**:

1. **本地设备和用户设备区分**
   ```cpp
   // 本地设备（通过SSDP/mDNS发现）
   std::map<std::string, std::shared_ptr<MachineObject>> m_localMachineList;
   
   // 用户设备（通过云服务查询）
   std::map<std::string, std::shared_ptr<MachineObject>> m_userMachineList;
   ```

2. **设备选择管理**
   ```cpp
   bool setSelectedMachine(const std::string& deviceId);
   std::shared_ptr<MachineObject> getSelectedMachine() const;
   ```

3. **设备订阅管理**
   ```cpp
   void subscribeDeviceList(const std::vector<std::string>& devList);
   void addUserSubscribe();
   void delUserSubscribe();
   ```

4. **设备刷新机制**
   ```cpp
   void startRefresher();
   void stopRefresher();
   ```

### 3.4 类型定义增强

**新增枚举**:

1. **连接方式 (ConnectionType)**
   - `Unknown`: 未知
   - `LAN`: 本地网络连接
   - `Cloud`: 云服务连接
   - `USB`: USB直连
   - `Hybrid`: 混合模式

2. **绑定状态 (BindState)**
   - `Unbound`: 未绑定
   - `Binding`: 绑定中
   - `Bound`: 已绑定
   - `Unbinding`: 解绑中

**扩展结构体**:

1. **DeviceInfo扩展**
   ```cpp
   ConnectionType connectionType;      // 连接方式
   BindState bindState;                // 绑定状态
   std::string accessCode;             // 访问码
   std::string userAccessCode;         // 用户访问码
   bool isLocalDevice;                 // 是否为本地设备
   bool isUserDevice;                  // 是否为用户设备
   ```

2. **DeviceState扩展**
   ```cpp
   double chamberTemperature;          // 腔室温度
   double fanSpeed;                    // 风扇速度
   double chamberFanSpeed;             // 腔室风扇速度
   int64_t remainingTime;              // 剩余时间
   int64_t elapsedTime;                // 已用时间
   bool isConnected;                   // 是否已连接
   ConnectionType activeConnectionType; // 当前活跃连接方式
   ```

## 4. 架构对比

### 4.1 BambuStudio架构

```
GUI层
  ↓
DeviceManager (设备管理器)
  ├── localMachineList (本地设备)
  ├── userMachineList (用户设备)
  └── selected_machine (选中设备)
      ↓
MachineObject (设备对象)
  ├── DevInfo (设备信息)
  ├── DevAxis (轴控制)
  ├── DevBed (热床)
  ├── DevFilaSystem (耗材系统)
  └── ... (其他子系统)
      ↓
NetworkAgent (网络代理)
  ├── MQTT (云服务)
  ├── HTTP (REST API)
  └── SSDP (本地发现)
```

### 4.2 DeviceManager增强后架构

```
应用层
  ↓
DeviceManager (设备管理器) [增强]
  ├── localMachineList (本地设备) [新增]
  ├── userMachineList (用户设备) [新增]
  ├── selected_machine (选中设备) [新增]
  └── DeviceManagerRefresher (刷新器) [新增]
      ↓
MachineObject (设备对象) [新增]
  ├── DeviceInfo (设备信息)
  ├── DeviceState (设备状态)
  └── IDeviceSubsystem (子系统接口) [新增]
      ↓
NetworkAgent (网络代理) [新增]
  ├── MQTT (云服务)
  ├── HTTP (REST API)
  └── SSDP (本地发现)
```

## 5. 使用示例

### 5.1 初始化网络代理和设备管理器

```cpp
// 创建网络代理
auto networkAgent = std::make_shared<DeviceManager::NetworkAgent>();
networkAgent->initialize("./logs");
networkAgent->connectServer();

// 创建设备发现
auto discovery = std::make_shared<DeviceManager::DeviceDiscovery>();

// 创建设备管理器
auto deviceManager = std::make_shared<DeviceManager::DeviceManager>(discovery, networkAgent);
deviceManager->initialize();

// 设置网络消息回调
networkAgent->setOnMessageCallback(
    [deviceManager](const std::string& devId, const std::string& jsonStr) {
        deviceManager->onMachineAlive(jsonStr);
    }
);

// 开始刷新
deviceManager->startRefresher();
```

### 5.2 获取和管理设备

```cpp
// 获取本地设备
auto localDevices = deviceManager->getLocalMachineList();
for (const auto& pair : localDevices) {
    auto device = pair.second;
    std::cout << "Local Device: " << device->getDeviceName() << std::endl;
}

// 获取用户设备
auto userDevices = deviceManager->getUserMachineList();
for (const auto& pair : userDevices) {
    auto device = pair.second;
    std::cout << "User Device: " << device->getDeviceName() << std::endl;
}

// 设置选中设备
deviceManager->setSelectedMachine("device_001");
auto selected = deviceManager->getSelectedMachine();
if (selected) {
    std::cout << "Selected: " << selected->getDeviceName() << std::endl;
}
```

### 5.3 设备控制

```cpp
// 获取设备对象
auto device = deviceManager->getSelectedMachine();
if (device) {
    // 设置热床温度
    device->commandBedTemperature(60.0);
    
    // 设置喷嘴温度
    device->commandNozzleTemperature(220.0);
    
    // 开始打印
    device->commandStartPrint("/path/to/file.gcode");
    
    // 获取状态
    auto state = device->getState();
    std::cout << "Progress: " << state.printProgress << "%" << std::endl;
}
```

## 6. 待实现功能

以下功能已定义接口，但需要具体实现：

### 6.1 NetworkAgent实现

- [ ] MQTT客户端实现（使用Paho MQTT或其他库）
- [ ] HTTP客户端实现（使用libcurl或其他库）
- [ ] SSDP客户端实现（用于本地设备发现）
- [ ] WebSocket客户端实现（用于实时通信）
- [ ] SSL/TLS支持
- [ ] 消息队列和重试机制

### 6.2 MachineObject实现

- [ ] 设备子系统实现（热床、风扇、耗材等）
- [ ] JSON状态解析
- [ ] 命令序列化
- [ ] 状态更新通知机制

### 6.3 DeviceManager实现

- [ ] 设备刷新器实现
- [ ] 设备订阅管理实现
- [ ] 用户设备列表更新（从云服务）
- [ ] 设备状态同步机制

## 7. 后续优化建议

1. **性能优化**
   - 使用异步IO处理网络消息
   - 实现消息批处理
   - 优化状态更新频率

2. **错误处理**
   - 实现重连机制
   - 添加错误恢复策略
   - 完善日志记录

3. **扩展性**
   - 支持插件化子系统
   - 支持自定义通信协议
   - 支持设备类型扩展

4. **测试**
   - 单元测试
   - 集成测试
   - 性能测试

## 8. 参考文档

- BambuStudio设备管理系统架构设计文档
- BambuStudio设备管理系统代码分析文档
- BambuStudio设备管理系统学习引导文档

