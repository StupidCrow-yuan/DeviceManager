#pragma once

#include <string>
#include <chrono>
#include <cstdint>
#include <vector>
#include <map>
#include <variant>

namespace DeviceManager {

// 设备类型枚举
enum class DeviceType {
    FDM,        // FDM 3D打印机
    UV,         // UV打印机
    Hybrid      // 混合打印机（同时支持FDM和UV）
};

// 喷头类型枚举
enum class PrintheadType {
    FDM,        // FDM喷头
    UV,         // UV喷头
    Hybrid      // 混合喷头（同时支持FDM和UV）
};

// 喷头信息结构
struct PrintheadInfo {
    std::string printheadId;      // 喷头唯一ID
    std::string name;              // 喷头名称
    PrintheadType type;            // 喷头类型
    bool isActive;                 // 是否激活
    bool isAvailable;              // 是否可用
    int index;                     // 喷头索引（用于GCODE中的T命令）
};

// 设备状态枚举
enum class DeviceStatus {
    Offline,        // 离线
    Online,         // 在线
    Printing,       // 打印中
    Paused,         // 暂停
    Error,          // 错误
    Idle,           // 空闲
    WarmingUp       // 预热中
};

// 错误码
enum class ErrorCode {
    None = 0,
    ConnectionFailed = 1001,
    TemperatureError = 1002,
    MaterialEmpty = 1003,
    PlatformError = 1004,
    CuringLampError = 1005,
    UnknownError = 9999
};

// 设备连接方式
enum class ConnectionType {
    Unknown,        // 未知
    LAN,            // 本地网络连接（SSDP/mDNS发现）
    Cloud,          // 云服务连接（MQTT）
    USB,            // USB直连
    Hybrid          // 混合模式（同时支持LAN和Cloud）
};

// 设备绑定状态
enum class BindState {
    Unbound,        // 未绑定
    Binding,        // 绑定中
    Bound,          // 已绑定
    Unbinding       // 解绑中
};

// 设备信息结构
struct DeviceInfo {
    std::string deviceId;          // 设备唯一ID
    std::string name;              // 设备名称
    DeviceType type;               // 设备类型
    std::string model;             // 型号
    std::string firmwareVersion;   // 固件版本
    std::string ipAddress;         // IP地址
    std::string macAddress;        // MAC地址
    std::string serialNumber;      // 序列号
    std::chrono::system_clock::time_point lastSeen; // 最后发现时间
    
    // 连接相关
    ConnectionType connectionType = ConnectionType::Unknown; // 连接方式
    BindState bindState = BindState::Unbound;                  // 绑定状态
    std::string accessCode;                                    // 访问码（用于LAN连接）
    std::string userAccessCode;                                // 用户访问码（用于Cloud连接）
    bool isLocalDevice = true;                                  // 是否为本地设备（通过SSDP/mDNS发现）
    bool isUserDevice = false;                                  // 是否为用户设备（通过云服务查询）
    
    // 连接时间戳
    std::chrono::system_clock::time_point lastCloudMessageTime; // 最后云消息时间
    std::chrono::system_clock::time_point lastLanMessageTime;   // 最后本地消息时间
};

// 设备状态结构
struct DeviceState {
    DeviceStatus status = DeviceStatus::Offline;
    ErrorCode errorCode = ErrorCode::None;
    
    // 温度信息（FDM相关）
    double bedTemperature = 0.0;
    double nozzleTemperature = 0.0;
    double targetBedTemp = 0.0;
    double targetNozzleTemp = 0.0;
    double chamberTemperature = 0.0;  // 腔室温度
    double targetChamberTemp = 0.0;
    
    // 墨量信息（UV相关）
    double inkLevel = 100.0;       // 墨量百分比 0-100
    std::map<std::string, double> colorInkLevels; // 各颜色墨量
    
    // 平台信息
    double platformHeight = 0.0;  // 平台高度（mm）
    bool platformRaised = false;   // 平台是否升起
    
    // 固化灯信息（UV相关）
    bool curingLampOn = false;     // 固化灯是否开启
    double curingLampIntensity = 0.0; // 固化灯强度 0-100
    
    // 风扇信息（参考BambuStudio）
    double fanSpeed = 0.0;          // 风扇速度 0-100
    double chamberFanSpeed = 0.0;  // 腔室风扇速度 0-100
    
    // 打印进度
    double printProgress = 0.0;    // 打印进度 0-100
    std::string currentJobId;      // 当前任务ID
    int64_t remainingTime = 0;     // 剩余时间（秒）
    int64_t elapsedTime = 0;        // 已用时间（秒）
    
    // 连接状态（参考BambuStudio）
    bool isConnected = false;       // 是否已连接
    ConnectionType activeConnectionType = ConnectionType::Unknown; // 当前活跃连接方式
    
    std::chrono::system_clock::time_point timestamp; // 状态时间戳
};

// 任务优先级
enum class TaskPriority {
    Low = 0,
    Normal = 1,
    High = 2,
    Urgent = 3
};

// 任务状态
enum class TaskStatus {
    Pending,        // 等待中
    Queued,         // 已排队
    Running,        // 运行中
    Paused,         // 暂停
    Completed,      // 完成
    Failed,         // 失败
    Cancelled       // 取消
};

// 打印模式
enum class PrintMode {
    FDM_Only,       // 纯FDM打印（单模式）
    UV_Only,        // 纯UV打印（单模式）
    Hybrid          // 混合打印模式（FDM先打支架/底座，然后UV在表面喷墨水）
};

// 混合打印模式
enum class HybridPrintMode {
    SingleDevice,   // 单设备混合打印（一台Hybrid设备，共用一个平台）
    DualDevice      // 双设备混合打印（FDM + UV两台设备，共享平台）
};

// 任务类型
enum class TaskType {
    FDM,            // FDM打印任务
    UV,             // UV打印任务
    Hybrid          // 混合打印任务
};

// 打印任务结构
struct PrintTask {
    std::string taskId;            // 任务ID
    TaskType type;                 // 任务类型
    TaskPriority priority;         // 优先级
    TaskStatus status;             // 状态
    
    std::string deviceId;          // 目标设备ID（对于混合任务可能是多个）
    std::vector<std::string> deviceIds; // 多设备任务
    
    std::string filePath;          // 文件路径（.gcode 或 .raw）
    std::string fileName;          // 文件名
    
    // 打印模式
    PrintMode printMode = PrintMode::FDM_Only;
    
    // 混合任务特定参数
    struct HybridParams {
        // 混合打印模式
        HybridPrintMode mode = HybridPrintMode::SingleDevice;
        
        // 单设备模式（Hybrid设备）
        std::string hybridDeviceId;  // Hybrid设备ID（单设备模式）
        
        // 双设备模式（FDM + UV）
        std::string fdmDeviceId;     // FDM设备ID（双设备模式）
        std::string uvDeviceId;      // UV设备ID（双设备模式）
        
        // 平台传输（双设备模式）
        bool requiresPlatformTransfer = false;  // 是否需要平台传输
        std::string transferSystemId;           // 平台传输系统ID（可选）
        
        // 打印参数
        int fdmLayerCount = 0;       // FDM层数（支架/底座）
        int uvLayerCount = 0;        // UV层数（表面喷墨）
        std::vector<int> fdmLayers;  // FDM打印的层索引
        std::vector<int> uvLayers;   // UV打印的层索引
        
        // 混合打印流程控制
        bool fdmFirst = true;       // FDM先打印（默认：先打支架/底座）
        double fdmBaseHeight = 0.0;  // FDM底座高度（mm）
        double uvCoatingThickness = 0.1; // UV涂层厚度（mm）
        int curingTimeMs = 5000;    // 固化时间（毫秒）
        
        // 打印头切换（单设备模式）
        int printheadSwitchTimeMs = 2000; // 打印头切换时间（毫秒）
    } hybridParams;
    
    int retryCount = 0;            // 重试次数
    int maxRetries = 3;            // 最大重试次数
    
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point startedAt;
    std::chrono::system_clock::time_point completedAt;
    
    std::string errorMessage;      // 错误信息
    
    // 用户信息（APP绑定）
    std::string userId;             // 用户ID（APP用户）
    std::string userName;           // 用户名
    
    // 多喷头支持
    std::string printheadId;       // 目标喷头ID（单喷头任务）
    std::vector<std::string> printheadIds; // 多喷头任务
    bool useMultiPrinthead = false; // 是否使用多喷头模式
};

// 批次管理相关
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

// 电源管理相关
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

// 用户信息
struct UserInfo {
    std::string userId;             // 用户唯一ID
    std::string userName;           // 用户名
    std::string email;             // 邮箱
    std::string phone;              // 手机号
    std::string appToken;           // APP认证Token
    std::chrono::system_clock::time_point lastLogin; // 最后登录时间
};

// 设备绑定信息
struct DeviceBinding {
    std::string bindingId;          // 绑定ID
    std::string deviceId;           // 设备ID
    std::string userId;              // 用户ID
    std::string deviceName;          // 用户自定义设备名称
    bool isOwner = false;            // 是否为设备所有者
    bool isActive = true;            // 绑定是否激活
    std::chrono::system_clock::time_point boundAt; // 绑定时间
    std::chrono::system_clock::time_point lastUsed; // 最后使用时间
};

} // namespace DeviceManager

