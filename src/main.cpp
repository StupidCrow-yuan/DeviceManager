#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "device/MachineObject.h"
#include "discovery/DeviceDiscovery.h"
#include "network/NetworkAgent.h"
#include "queue/TaskQueue.h"
#include "coordinator/HybridCoordinator.h"
#include "api/RestApiServer.h"
#include "api/WebSocketServer.h"
#include "common/types.h"

#include <iostream>
#include <thread>
#include <chrono>
#include <memory>

using namespace DeviceManager;

// 创建示例虚拟设备
void createSampleDevices(std::shared_ptr<DeviceDiscovery> discovery) {
    // 创建FDM打印机
    DeviceInfo fdmDevice;
    fdmDevice.deviceId = "fdm_printer_001";
    fdmDevice.name = "FDM Printer 001";
    fdmDevice.type = DeviceType::FDM;
    fdmDevice.model = "FDM-3000";
    fdmDevice.firmwareVersion = "1.0.0";
    fdmDevice.ipAddress = "192.168.1.100";
    fdmDevice.macAddress = "00:11:22:33:44:55";
    fdmDevice.serialNumber = "FDM001234567";
    discovery->addVirtualDevice(fdmDevice);
    
    // 创建UV打印机
    DeviceInfo uvDevice;
    uvDevice.deviceId = "uv_printer_001";
    uvDevice.name = "UV Printer 001";
    uvDevice.type = DeviceType::UV;
    uvDevice.model = "UV-2000";
    uvDevice.firmwareVersion = "1.0.0";
    uvDevice.ipAddress = "192.168.1.101";
    uvDevice.macAddress = "00:11:22:33:44:56";
    uvDevice.serialNumber = "UV001234567";
    discovery->addVirtualDevice(uvDevice);
    
    // 创建混合打印机
    DeviceInfo hybridDevice;
    hybridDevice.deviceId = "hybrid_printer_001";
    hybridDevice.name = "Hybrid Printer 001";
    hybridDevice.type = DeviceType::Hybrid;
    hybridDevice.model = "HYBRID-5000";
    hybridDevice.firmwareVersion = "1.0.0";
    hybridDevice.ipAddress = "192.168.1.102";
    hybridDevice.macAddress = "00:11:22:33:44:57";
    hybridDevice.serialNumber = "HYB001234567";
    discovery->addVirtualDevice(hybridDevice);
    
    std::cout << "Created sample devices:" << std::endl;
    std::cout << "  - " << fdmDevice.name << " (" << fdmDevice.deviceId << ")" << std::endl;
    std::cout << "  - " << uvDevice.name << " (" << uvDevice.deviceId << ")" << std::endl;
    std::cout << "  - " << hybridDevice.name << " (" << hybridDevice.deviceId << ")" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "========================================" << std::endl;
    std::cout << "  Device Manager Service" << std::endl;
    std::cout << "  Version 1.0.0" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    
    // 解析命令行参数
    int restPort = 8080;
    int wsPort = 8081;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            restPort = std::stoi(argv[++i]);
        } else if (arg == "--ws-port" && i + 1 < argc) {
            wsPort = std::stoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: device_manager [options]" << std::endl;
            std::cout << "Options:" << std::endl;
            std::cout << "  --port <port>      REST API port (default: 8080)" << std::endl;
            std::cout << "  --ws-port <port>   WebSocket port (default: 8081)" << std::endl;
            std::cout << "  --help, -h         Show this help message" << std::endl;
            return 0;
        }
    }
    
    try {
        // 1. 创建设备发现服务
        std::cout << "[1/6] Initializing device discovery..." << std::endl;
        auto discovery = std::make_shared<DeviceDiscovery>();
        discovery->startScanning();
        
        // 创建示例设备
        createSampleDevices(discovery);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        // 2. 创建网络代理（参考BambuStudio）
        std::cout << "[2/7] Initializing network agent..." << std::endl;
        auto networkAgent = std::make_shared<NetworkAgent>();
        if (!networkAgent->initialize("./logs")) {
            std::cerr << "Failed to initialize network agent" << std::endl;
            return 1;
        }
        
        // 3. 创建设备管理器（支持NetworkAgent）
        std::cout << "[3/7] Initializing device manager..." << std::endl;
        auto deviceManager = std::make_shared<DeviceManager>(discovery, networkAgent);
        if (!deviceManager->initialize()) {
            std::cerr << "Failed to initialize device manager" << std::endl;
            return 1;
        }
        deviceManager->startMonitoring();
        
        // 设置网络消息回调（参考BambuStudio）
        networkAgent->setOnMessageCallback(
            [deviceManager](const std::string& devId, const std::string& jsonStr) {
                // 处理设备消息
                deviceManager->onMachineAlive(jsonStr);
            }
        );
        
        // 开始设备刷新器（参考BambuStudio）
        deviceManager->startRefresher();
        
        // 4. 创建任务队列
        std::cout << "[4/7] Initializing task queue..." << std::endl;
        auto taskQueue = std::make_shared<TaskQueue>();
        
        // 设置任务执行器
        taskQueue->setTaskExecutor([deviceManager](const PrintTask& task) -> bool {
            auto device = deviceManager->getDevice(task.deviceId);
            if (!device) {
                return false;
            }
            
            // 开始打印
            auto future = device->startPrint(task.filePath);
            return future.get();
        });
        
        taskQueue->start();
        
        // 5. 创建混合打印协调器
        std::cout << "[5/7] Initializing hybrid coordinator..." << std::endl;
        auto hybridCoordinator = std::make_shared<HybridCoordinator>(deviceManager, taskQueue);
        
        // 6. 创建设备绑定管理器
        std::cout << "[6/7] Initializing device binding manager..." << std::endl;
        auto bindingManager = std::make_shared<DeviceBindingManager>();
        
        // 7. 创建REST API服务器
        std::cout << "[7/7] Starting REST API server on port " << restPort << "..." << std::endl;
        auto restApi = std::make_shared<RestApiServer>(deviceManager, taskQueue, hybridCoordinator, bindingManager);
        if (!restApi->start(restPort)) {
            std::cerr << "Failed to start REST API server" << std::endl;
            return 1;
        }
        
        // 8. 创建WebSocket服务器
        std::cout << "[8/8] Starting WebSocket server on port " << wsPort << "..." << std::endl;
        auto wsServer = std::make_shared<WebSocketServer>();
        if (!wsServer->start(wsPort)) {
            std::cerr << "Failed to start WebSocket server" << std::endl;
            return 1;
        }
        
        // 注册通知回调
        deviceManager->registerStateChangeCallback(
            [wsServer](const std::string& deviceId, const DeviceState& state) {
                wsServer->notifyDeviceState(deviceId, state);
            }
        );
        
        taskQueue->registerStatusCallback(
            [wsServer](const PrintTask& task) {
                wsServer->notifyTaskStatus(task);
            }
        );
        
        std::cout << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "  Device Manager Service Started!" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "REST API: http://localhost:" << restPort << std::endl;
        std::cout << "WebSocket: ws://localhost:" << wsPort << std::endl;
        std::cout << std::endl;
        
        // 显示设备信息（参考BambuStudio）
        auto localDevices = deviceManager->getLocalMachineList();
        auto userDevices = deviceManager->getUserMachineList();
        std::cout << "Device Status:" << std::endl;
        std::cout << "  Local Devices: " << localDevices.size() << std::endl;
        std::cout << "  User Devices: " << userDevices.size() << std::endl;
        std::cout << std::endl;
        
        std::cout << "API Endpoints:" << std::endl;
        std::cout << "  GET  /api/devices              - List all devices" << std::endl;
        std::cout << "  GET  /api/device?deviceId=xxx   - Get device info" << std::endl;
        std::cout << "  GET  /api/device/state?deviceId=xxx - Get device state" << std::endl;
        std::cout << "  GET  /api/device/local          - List local devices" << std::endl;
        std::cout << "  GET  /api/device/user           - List user devices" << std::endl;
        std::cout << "  GET  /api/tasks                 - List all tasks" << std::endl;
        std::cout << "  GET  /api/task?taskId=xxx       - Get task info" << std::endl;
        std::cout << std::endl;
        std::cout << "Press Ctrl+C to stop..." << std::endl;
        std::cout << std::endl;
        
        // 主循环
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            
            // 可以在这里添加定期任务，比如：
            // - 检查设备健康状态
            // - 清理旧的历史记录
            // - 生成统计报告
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

