# Unity集成指南

## 概述

设备管理系统设计为**独立进程**，通过HTTP REST API和WebSocket与Unity应用通信。这种设计参考了Bambu Studio的架构，设备管理作为独立服务运行。

## 架构设计

### 进程架构

```
┌─────────────────────────────────────────┐
│         Unity Application                │
│  (用户界面、3D模型展示、交互设计)          │
└──────────────┬──────────────────────────┘
               │ HTTP REST API
               │ WebSocket
               │
┌──────────────▼──────────────────────────┐
│    Device Manager Service               │
│    (独立进程，后台服务)                   │
│  - 设备发现与管理                        │
│  - 任务队列                              │
│  - 混合打印协调                          │
│  - 设备绑定管理                          │
└──────────────┬──────────────────────────┘
               │
┌──────────────▼──────────────────────────┐
│         Physical Devices                │
│  (FDM打印机、UV打印机)                   │
└─────────────────────────────────────────┘
```

### 通信方式

1. **HTTP REST API** (端口8080)
   - Unity通过HTTP请求提交任务、查询状态
   - 设备绑定管理
   - 设备控制命令

2. **WebSocket** (端口8081)
   - 实时状态推送
   - 任务状态更新
   - 错误通知

## Unity集成方案

### 方案1：独立进程（推荐）

设备管理系统作为独立后台服务运行，Unity通过HTTP/WebSocket通信。

**优点**：
- 进程隔离，稳定性好
- 设备管理服务可独立更新
- 支持多Unity实例共享设备
- 参考Bambu Studio设计

**实现方式**：
```csharp
// Unity C# 代码示例
public class DeviceManagerClient
{
    private string apiBaseUrl = "http://localhost:8080";
    private WebSocket ws;
    
    // 获取设备列表
    public async Task<List<DeviceInfo>> GetDevices()
    {
        var response = await HttpClient.GetAsync($"{apiBaseUrl}/api/devices");
        var json = await response.Content.ReadAsStringAsync();
        return JsonUtility.FromJson<DeviceListResponse>(json).devices;
    }
    
    // 提交打印任务
    public async Task<string> SubmitTask(PrintTask task)
    {
        var json = JsonUtility.ToJson(task);
        var content = new StringContent(json, Encoding.UTF8, "application/json");
        var response = await HttpClient.PostAsync($"{apiBaseUrl}/api/task/submit", content);
        var result = await response.Content.ReadAsStringAsync();
        return JsonUtility.FromJson<TaskResponse>(result).taskId;
    }
    
    // WebSocket连接
    public void ConnectWebSocket()
    {
        ws = new WebSocket($"ws://localhost:8081");
        ws.OnMessage += (sender, e) => {
            var notification = JsonUtility.FromJson<Notification>(e.Data);
            HandleNotification(notification);
        };
        ws.Connect();
    }
}
```

### 方案2：Unity插件集成

将设备管理系统编译为Unity Native Plugin，在Unity中直接调用。

**优点**：
- 集成紧密
- 性能更好（无网络开销）

**缺点**：
- 耦合度高
- 更新困难
- 不支持多实例

**实现方式**：
```csharp
// Unity C# 接口
[DllImport("DeviceManagerPlugin")]
public static extern IntPtr CreateDeviceManager();

[DllImport("DeviceManagerPlugin")]
public static extern int GetDeviceCount(IntPtr manager);

[DllImport("DeviceManagerPlugin")]
public static extern void GetDevices(IntPtr manager, DeviceInfo[] devices, int count);
```

## 推荐方案：独立进程 + Unity UI入口

参考Bambu Studio的app设计，在Unity中提供"设备管理"入口：

### Unity UI设计

```
Main Menu
├── 设计模式 (3D模型设计)
├── 预览模式 (模型预览)
├── 设备管理 ← 点击进入设备管理界面
│   ├── 我的设备
│   ├── 添加设备
│   ├── 设备状态
│   └── 打印历史
└── 设置
```

### Unity设备管理界面

```csharp
public class DeviceManagementUI : MonoBehaviour
{
    [SerializeField] private Transform deviceListParent;
    [SerializeField] private GameObject deviceItemPrefab;
    
    private DeviceManagerClient client;
    
    void Start()
    {
        client = new DeviceManagerClient();
        client.ConnectWebSocket();
        LoadDevices();
    }
    
    async void LoadDevices()
    {
        var devices = await client.GetDevices();
        foreach (var device in devices)
        {
            var item = Instantiate(deviceItemPrefab, deviceListParent);
            item.GetComponent<DeviceItemUI>().Setup(device);
        }
    }
    
    public void OnAddDeviceClicked()
    {
        // 打开添加设备对话框
        AddDeviceDialog.Show();
    }
    
    public void OnDeviceSelected(DeviceInfo device)
    {
        // 显示设备详情
        DeviceDetailPanel.Show(device);
    }
}
```

## API集成示例

### 1. 设备绑定

```csharp
// 绑定设备到当前用户
public async Task<string> BindDevice(string deviceId, string customName)
{
    var request = new BindDeviceRequest
    {
        userId = GetCurrentUserId(),
        deviceId = deviceId,
        deviceName = customName
    };
    
    var json = JsonUtility.ToJson(request);
    var content = new StringContent(json, Encoding.UTF8, "application/json");
    var response = await HttpClient.PostAsync($"{apiBaseUrl}/api/device/bind", content);
    var result = await response.Content.ReadAsStringAsync();
    return JsonUtility.FromJson<BindResponse>(result).bindingId;
}
```

### 2. 提交打印任务

```csharp
// 提交FDM打印任务
public async Task<string> SubmitFdmTask(string deviceId, string gcodePath)
{
    var task = new PrintTask
    {
        type = TaskType.FDM,
        deviceId = deviceId,
        filePath = gcodePath,
        fileName = Path.GetFileName(gcodePath),
        priority = TaskPriority.Normal,
        userId = GetCurrentUserId()
    };
    
    return await client.SubmitTask(task);
}

// 提交混合打印任务
public async Task<string> SubmitHybridTask(
    string fdmDeviceId, 
    string uvDeviceId,
    string fdmGcodePath,
    string uvRawPath)
{
    var task = new PrintTask
    {
        type = TaskType.Hybrid,
        printMode = PrintMode.Hybrid,
        hybridParams = new HybridParams
        {
            fdmDeviceId = fdmDeviceId,
            uvDeviceId = uvDeviceId,
            fdmFirst = true, // FDM先打印
            fdmBaseHeight = 10.0, // 底座高度10mm
            uvCoatingThickness = 0.1 // UV涂层0.1mm
        },
        filePath = fdmGcodePath, // FDM文件
        priority = TaskPriority.Normal,
        userId = GetCurrentUserId()
    };
    
    return await client.SubmitTask(task);
}
```

### 3. 实时状态监听

```csharp
public class DeviceStatusMonitor : MonoBehaviour
{
    private WebSocket ws;
    private Dictionary<string, DeviceState> deviceStates = new();
    
    void Start()
    {
        ws = new WebSocket("ws://localhost:8081");
        ws.OnMessage += OnWebSocketMessage;
        ws.Connect();
    }
    
    void OnWebSocketMessage(object sender, MessageEventArgs e)
    {
        var notification = JsonUtility.FromJson<Notification>(e.Data);
        
        switch (notification.type)
        {
            case "device_state":
                UpdateDeviceState(notification.deviceId, notification.state);
                break;
            case "task_status":
                UpdateTaskStatus(notification.taskId, notification.status);
                break;
            case "error":
                ShowError(notification.deviceId, notification.message);
                break;
        }
    }
    
    void UpdateDeviceState(string deviceId, DeviceState state)
    {
        deviceStates[deviceId] = state;
        
        // 更新UI
        if (deviceStateUIs.ContainsKey(deviceId))
        {
            deviceStateUIs[deviceId].UpdateState(state);
        }
    }
}
```

## 部署配置

### 开发环境

1. **启动设备管理服务**：
```bash
./device_manager --port 8080 --ws-port 8081
```

2. **Unity中配置API地址**：
```csharp
// DeviceManagerConfig.cs
public static class DeviceManagerConfig
{
    public static string ApiBaseUrl = "http://localhost:8080";
    public static string WebSocketUrl = "ws://localhost:8081";
}
```

### 生产环境

1. **作为系统服务运行**（Windows Service / Linux systemd）
2. **配置防火墙规则**
3. **使用HTTPS/WSS**（生产环境）

## 数据模型

### Unity C# 数据模型

```csharp
[Serializable]
public class DeviceInfo
{
    public string deviceId;
    public string name;
    public DeviceType type;
    public string model;
    public string ipAddress;
    public string macAddress;
}

[Serializable]
public class DeviceState
{
    public DeviceStatus status;
    public double printProgress;
    public double bedTemperature;
    public double nozzleTemperature;
    public double inkLevel;
}

[Serializable]
public class PrintTask
{
    public string taskId;
    public TaskType type;
    public PrintMode printMode;
    public string deviceId;
    public string filePath;
    public string fileName;
    public TaskPriority priority;
    public HybridParams hybridParams;
}

[Serializable]
public class HybridParams
{
    public string fdmDeviceId;
    public string uvDeviceId;
    public bool fdmFirst;
    public double fdmBaseHeight;
    public double uvCoatingThickness;
}
```

## 最佳实践

1. **异步操作**：所有API调用使用async/await
2. **错误处理**：实现重试机制和错误提示
3. **状态缓存**：本地缓存设备状态，减少API调用
4. **连接管理**：实现WebSocket自动重连
5. **用户认证**：集成用户系统，支持多用户

## 参考

- [Bambu Studio App](https://github.com/bambulab/BambuStudio) - 参考其设备管理UI设计
- [Unity WebSocket](https://github.com/endel/NativeWebSocket) - Unity WebSocket库
- [Unity HTTP Client](https://docs.unity3d.com/Packages/com.unity.nuget.newtonsoft-json@3.0/manual/index.html) - Unity HTTP请求

