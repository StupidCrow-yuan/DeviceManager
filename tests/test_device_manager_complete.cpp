/**
 * @file test_device_manager_complete.cpp
 * @brief 设备管理系统完整测试程序
 * 
 * 完整测试Device Manager Service的所有功能：
 * - 设备发现
 * - 设备管理
 * - 任务队列
 * - 混合打印协调（单设备和双设备模式）
 * - 设备绑定
 * - API接口测试
 */

#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/DeviceDiscovery.h"
#include "queue/TaskQueue.h"
#include "coordinator/HybridCoordinator.h"
#include "coordinator/FDMPrintProcessor.h"
#include "coordinator/UVPrintProcessor.h"
#include "binding/DeviceBindingManager.h"
#include "common/types.h"

#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <memory>
#include <sstream>
#include <vector>
#include <map>

using namespace DeviceManager;

// 颜色输出（Windows/Linux兼容）
#ifdef _WIN32
#include <windows.h>
class ColorOutput {
public:
    static void setColor(int color) {
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, color);
    }
    static void reset() {
        setColor(7);
    }
};
#else
class ColorOutput {
public:
    static void setColor(int color) {
        std::cout << "\033[" << color << "m";
    }
    static void reset() {
        std::cout << "\033[0m";
    }
};
#endif

// 打印分隔线
void printSeparator(const std::string& title = "") {
    std::cout << "\n";
    ColorOutput::setColor(14);
    std::cout << "========================================" << std::endl;
    if (!title.empty()) {
        std::cout << "  " << title << std::endl;
        std::cout << "========================================" << std::endl;
    }
    ColorOutput::reset();
}

// 打印信息
void printInfo(const std::string& message) {
    ColorOutput::setColor(11);
    std::cout << "[INFO] " << message << std::endl;
    ColorOutput::reset();
}

// 打印成功
void printSuccess(const std::string& message) {
    ColorOutput::setColor(10);
    std::cout << "[SUCCESS] " << message << std::endl;
    ColorOutput::reset();
}

// 打印错误
void printError(const std::string& message) {
    ColorOutput::setColor(12);
    std::cout << "[ERROR] " << message << std::endl;
    ColorOutput::reset();
}

// 打印警告
void printWarning(const std::string& message) {
    ColorOutput::setColor(14);
    std::cout << "[WARNING] " << message << std::endl;
    ColorOutput::reset();
}

// 打印设备信息
void printDeviceInfo(const DeviceInfo& info) {
    std::cout << "  设备ID: " << info.deviceId << std::endl;
    std::cout << "  名称: " << info.name << std::endl;
    std::cout << "  类型: ";
    switch (info.type) {
        case DeviceType::FDM: std::cout << "FDM"; break;
        case DeviceType::UV: std::cout << "UV"; break;
        case DeviceType::Hybrid: std::cout << "Hybrid"; break;
    }
    std::cout << std::endl;
    std::cout << "  型号: " << info.model << std::endl;
    std::cout << "  IP地址: " << info.ipAddress << std::endl;
    std::cout << "  MAC地址: " << info.macAddress << std::endl;
}

// 打印设备状态
void printDeviceState(const DeviceState& state) {
    std::cout << "  状态: ";
    switch (state.status) {
        case DeviceStatus::Offline: std::cout << "离线"; break;
        case DeviceStatus::Online: std::cout << "在线"; break;
        case DeviceStatus::Printing: std::cout << "打印中"; break;
        case DeviceStatus::Paused: std::cout << "暂停"; break;
        case DeviceStatus::Error: std::cout << "错误"; break;
        case DeviceStatus::Idle: std::cout << "空闲"; break;
        case DeviceStatus::WarmingUp: std::cout << "预热中"; break;
    }
    std::cout << std::endl;
    
    if (state.status == DeviceStatus::Printing) {
        std::cout << "  打印进度: " << std::fixed << std::setprecision(1) 
                  << state.printProgress << "%" << std::endl;
    }
    
    if (state.bedTemperature > 0) {
        std::cout << "  热床温度: " << state.bedTemperature << "°C" << std::endl;
    }
    
    if (state.nozzleTemperature > 0) {
        std::cout << "  喷嘴温度: " << state.nozzleTemperature << "°C" << std::endl;
    }
    
    if (state.inkLevel < 100.0) {
        std::cout << "  墨量: " << state.inkLevel << "%" << std::endl;
    }
}

// 创建测试设备
void createTestDevices(std::shared_ptr<DeviceDiscovery> discovery) {
    printInfo("创建测试设备...");
    
    // FDM设备
    DeviceInfo fdmDevice;
    fdmDevice.deviceId = "test_fdm_001";
    fdmDevice.name = "Test FDM Printer";
    fdmDevice.type = DeviceType::FDM;
    fdmDevice.model = "FDM-3000";
    fdmDevice.firmwareVersion = "1.0.0";
    fdmDevice.ipAddress = "192.168.1.100";
    fdmDevice.macAddress = "00:11:22:33:44:55";
    discovery->addVirtualDevice(fdmDevice);
    
    // UV设备
    DeviceInfo uvDevice;
    uvDevice.deviceId = "test_uv_001";
    uvDevice.name = "Test UV Printer";
    uvDevice.type = DeviceType::UV;
    uvDevice.model = "UV-2000";
    uvDevice.firmwareVersion = "1.0.0";
    uvDevice.ipAddress = "192.168.1.101";
    uvDevice.macAddress = "00:11:22:33:44:56";
    discovery->addVirtualDevice(uvDevice);
    
    // Hybrid设备
    DeviceInfo hybridDevice;
    hybridDevice.deviceId = "test_hybrid_001";
    hybridDevice.name = "Test Hybrid Printer";
    hybridDevice.type = DeviceType::Hybrid;
    hybridDevice.model = "HYBRID-5000";
    hybridDevice.firmwareVersion = "1.0.0";
    hybridDevice.ipAddress = "192.168.1.102";
    hybridDevice.macAddress = "00:11:22:33:44:57";
    discovery->addVirtualDevice(hybridDevice);
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    printSuccess("测试设备创建完成");
}

// 测试1：设备发现
void testDeviceDiscovery(std::shared_ptr<DeviceDiscovery> discovery) {
    printSeparator("测试1: 设备发现");
    
    auto devices = discovery->getDiscoveredDevices();
    printInfo("发现 " + std::to_string(devices.size()) + " 个设备");
    
    for (const auto& device : devices) {
        printDeviceInfo(device);
        std::cout << std::endl;
    }
    
    printSuccess("设备发现测试完成");
}

// 测试2：设备管理
void testDeviceManager(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试2: 设备管理");
    
    auto devices = deviceManager->getAllDevices();
    printInfo("已注册设备数量: " + std::to_string(devices.size()));
    
    if (devices.empty()) {
        printError("没有已注册的设备");
        return;
    }
    
    // 连接第一个设备
    auto firstDevice = devices[0];
    auto deviceInfo = firstDevice->getInfo();
    
    printInfo("连接设备: " + deviceInfo.deviceId);
    bool connected = deviceManager->connectDevice(deviceInfo.deviceId);
    if (connected) {
        printSuccess("设备连接成功");
    } else {
        printError("设备连接失败");
    }
    
    // 获取设备状态
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    auto state = deviceManager->getDeviceState(deviceInfo.deviceId);
    printInfo("设备状态:");
    printDeviceState(state);
    
    printSuccess("设备管理测试完成");
}

// 测试3：FDM打印处理器
void testFDMProcessor(std::shared_ptr<FDMPrintProcessor> fdmProcessor) {
    printSeparator("测试3: FDM打印处理器");
    
    std::string deviceId = "test_fdm_001";
    
    printInfo("测试FDM打印执行...");
    
    printInfo("测试FDM打印执行...");
    bool success = fdmProcessor->executePrint(deviceId, "/test/model.gcode", 60.0, 210.0);
    if (success) {
        printSuccess("FDM打印任务已启动");
        
        // 监控进度
        printInfo("监控打印进度（5秒）...");
        for (int i = 0; i < 5; ++i) {
            double progress = fdmProcessor->getPrintProgress(deviceId);
            std::cout << "  进度: " << std::fixed << std::setprecision(1) 
                      << progress << "%" << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } else {
        printError("FDM打印任务启动失败");
    }
    
    printSuccess("FDM打印处理器测试完成");
}

// 测试4：UV打印处理器
void testUVProcessor(std::shared_ptr<UVPrintProcessor> uvProcessor) {
    printSeparator("测试4: UV打印处理器");
    
    std::string deviceId = "test_uv_001";
    
    printInfo("测试UV打印执行...");
    
    printInfo("测试UV打印执行...");
    bool success = uvProcessor->executePrint(deviceId, "/test/image.raw", 10.0, 100.0, 5000);
    if (success) {
        printSuccess("UV打印任务已启动并完成（包含固化）");
    } else {
        printError("UV打印任务启动失败");
    }
    
    printSuccess("UV打印处理器测试完成");
}

// 测试5：单设备混合打印
void testHybridSingleDevice(std::shared_ptr<HybridCoordinator> coordinator) {
    printSeparator("测试5: 单设备混合打印");
    
    PrintTask hybridTask;
    hybridTask.type = TaskType::Hybrid;
    hybridTask.printMode = PrintMode::Hybrid;
    hybridTask.hybridParams.mode = HybridPrintMode::SingleDevice;
    hybridTask.hybridParams.hybridDeviceId = "test_hybrid_001";
    hybridTask.hybridParams.fdmLayerCount = 5;
    hybridTask.hybridParams.uvLayerCount = 3;
    hybridTask.hybridParams.printheadSwitchTimeMs = 2000;
    
    printInfo("提交单设备混合打印任务...");
    bool success = coordinator->executeHybridTask(hybridTask);
    if (success) {
        printSuccess("混合任务已提交");
        
        // 监控混合任务状态
        printInfo("监控混合任务状态（10秒）...");
        for (int i = 0; i < 10; ++i) {
            auto state = coordinator->getHybridTaskState(hybridTask.taskId);
            std::cout << "  [" << (i + 1) << "] "
                      << "FDM层: " << state.currentFdmLayer << "/" << state.totalFdmLayers
                      << ", UV层: " << state.currentUvLayer << "/" << state.totalUvLayers
                      << ", 模式: " << (state.mode == HybridPrintMode::SingleDevice ? "单设备" : "双设备")
                      << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } else {
        printError("混合任务提交失败");
    }
    
    printSuccess("单设备混合打印测试完成");
}

// 测试6：双设备混合打印
void testHybridDualDevice(std::shared_ptr<HybridCoordinator> coordinator) {
    printSeparator("测试6: 双设备混合打印");
    
    PrintTask hybridTask;
    hybridTask.type = TaskType::Hybrid;
    hybridTask.printMode = PrintMode::Hybrid;
    hybridTask.hybridParams.mode = HybridPrintMode::DualDevice;
    hybridTask.hybridParams.fdmDeviceId = "test_fdm_001";
    hybridTask.hybridParams.uvDeviceId = "test_uv_001";
    hybridTask.hybridParams.requiresPlatformTransfer = true;
    hybridTask.hybridParams.fdmLayerCount = 5;
    hybridTask.hybridParams.uvLayerCount = 3;
    
    printInfo("提交双设备混合打印任务...");
    bool success = coordinator->executeHybridTask(hybridTask);
    if (success) {
        printSuccess("混合任务已提交");
        
        // 监控混合任务状态
        printInfo("监控混合任务状态（10秒）...");
        for (int i = 0; i < 10; ++i) {
            auto state = coordinator->getHybridTaskState(hybridTask.taskId);
            std::cout << "  [" << (i + 1) << "] "
                      << "FDM层: " << state.currentFdmLayer << "/" << state.totalFdmLayers
                      << ", UV层: " << state.currentUvLayer << "/" << state.totalUvLayers
                      << ", 平台传输: " << (state.platformTransferred ? "是" : "否")
                      << ", 模式: " << (state.mode == HybridPrintMode::SingleDevice ? "单设备" : "双设备")
                      << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } else {
        printError("混合任务提交失败");
    }
    
    printSuccess("双设备混合打印测试完成");
}

// 测试7：任务队列
void testTaskQueue(std::shared_ptr<TaskQueue> taskQueue,
                   std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试7: 任务队列");
    
    // 设置任务执行器
    taskQueue->setTaskExecutor([deviceManager](const PrintTask& task) -> bool {
        auto device = deviceManager->getDevice(task.deviceId);
        if (!device) {
            return false;
        }
        
        printInfo("执行任务: " + task.taskId);
        auto future = device->startPrint(task.filePath);
        return future.get();
    });
    
    taskQueue->start();
    
    // 提交多个测试任务
    std::vector<std::string> taskIds;
    
    // FDM任务
    PrintTask fdmTask;
    fdmTask.type = TaskType::FDM;
    fdmTask.deviceId = "test_fdm_001";
    fdmTask.filePath = "/test/fdm_model.gcode";
    fdmTask.fileName = "fdm_model.gcode";
    fdmTask.priority = TaskPriority::Normal;
    std::string fdmTaskId = taskQueue->submitTask(fdmTask);
    taskIds.push_back(fdmTaskId);
    printInfo("提交FDM任务: " + fdmTaskId);
    
    // UV任务
    PrintTask uvTask;
    uvTask.type = TaskType::UV;
    uvTask.deviceId = "test_uv_001";
    uvTask.filePath = "/test/uv_image.raw";
    uvTask.fileName = "uv_image.raw";
    uvTask.priority = TaskPriority::High;
    std::string uvTaskId = taskQueue->submitTask(uvTask);
    taskIds.push_back(uvTaskId);
    printInfo("提交UV任务: " + uvTaskId);
    
    // 等待任务执行
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    // 获取任务状态
    printInfo("任务状态:");
    for (const auto& taskId : taskIds) {
        auto task = taskQueue->getTask(taskId);
        std::cout << "  任务ID: " << task.taskId << std::endl;
        std::cout << "  类型: ";
        switch (task.type) {
            case TaskType::FDM: std::cout << "FDM"; break;
            case TaskType::UV: std::cout << "UV"; break;
            case TaskType::Hybrid: std::cout << "Hybrid"; break;
        }
        std::cout << std::endl;
        std::cout << "  状态: ";
        switch (task.status) {
            case TaskStatus::Pending: std::cout << "等待中"; break;
            case TaskStatus::Queued: std::cout << "已排队"; break;
            case TaskStatus::Running: std::cout << "运行中"; break;
            case TaskStatus::Paused: std::cout << "暂停"; break;
            case TaskStatus::Completed: std::cout << "完成"; break;
            case TaskStatus::Failed: std::cout << "失败"; break;
            case TaskStatus::Cancelled: std::cout << "取消"; break;
        }
        std::cout << std::endl;
        std::cout << std::endl;
    }
    
    printSuccess("任务队列测试完成");
}

// 测试8：设备绑定
void testDeviceBinding(std::shared_ptr<DeviceBindingManager> bindingManager) {
    printSeparator("测试8: 设备绑定");
    
    std::string userId = "user_001";
    std::string deviceId = "test_fdm_001";
    
    printInfo("绑定设备到用户...");
    std::string bindingId = bindingManager->bindDevice(userId, deviceId, "我的FDM打印机");
    if (!bindingId.empty()) {
        printSuccess("绑定成功: " + bindingId);
    } else {
        printError("绑定失败");
        return;
    }
    
    // 获取用户设备列表
    auto userDevices = bindingManager->getUserDevices(userId);
    printInfo("用户设备数量: " + std::to_string(userDevices.size()));
    
    for (const auto& binding : userDevices) {
        std::cout << "  设备: " << binding.deviceName 
                  << " (" << binding.deviceId << ")" << std::endl;
    }
    
    // 绑定另一个设备
    std::string uvDeviceId = "test_uv_001";
    std::string uvBindingId = bindingManager->bindDevice(userId, uvDeviceId, "我的UV打印机");
    if (!uvBindingId.empty()) {
        printSuccess("绑定UV设备成功: " + uvBindingId);
    }
    
    // 获取设备用户列表
    auto deviceUsers = bindingManager->getDeviceUsers(deviceId);
    printInfo("设备用户数量: " + std::to_string(deviceUsers.size()));
    
    printSuccess("设备绑定测试完成");
}

// 测试9：设备状态监控
void testDeviceMonitoring(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试9: 设备状态监控");
    
    auto devices = deviceManager->getAllDevices();
    if (devices.empty()) {
        printError("没有设备");
        return;
    }
    
    // 注册状态回调
    bool stateChanged = false;
    deviceManager->registerStateChangeCallback(
        [&stateChanged](const std::string& deviceId, const DeviceState& state) {
            stateChanged = true;
            std::cout << "  [回调] 设备状态变化: " << deviceId << std::endl;
        }
    );
    
    auto device = devices[0];
    auto deviceInfo = device->getInfo();
    
    printInfo("监控设备: " + deviceInfo.deviceId);
    printInfo("监控10秒，观察状态变化...");
    
    for (int i = 0; i < 10; ++i) {
        auto state = deviceManager->getDeviceState(deviceInfo.deviceId);
        std::cout << "  [" << (i + 1) << "] ";
        printDeviceState(state);
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    if (stateChanged) {
        printSuccess("状态变化回调已触发");
    }
    
    printSuccess("设备状态监控测试完成");
}

// 测试10：完整工作流
void testCompleteWorkflow(
    std::shared_ptr<DeviceManager> deviceManager,
    std::shared_ptr<TaskQueue> taskQueue,
    std::shared_ptr<HybridCoordinator> coordinator) {
    
    printSeparator("测试10: 完整工作流");
    
    printInfo("模拟完整打印工作流...");
    
    // 1. 设备发现和连接
    printInfo("步骤1: 设备发现和连接");
    auto devices = deviceManager->getAllDevices();
    if (devices.empty()) {
        printError("没有设备");
        return;
    }
    
    auto device = devices[0];
    auto deviceInfo = device->getInfo();
    deviceManager->connectDevice(deviceInfo.deviceId);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    printSuccess("设备已连接");
    
    // 2. 提交打印任务
    printInfo("步骤2: 提交打印任务");
    PrintTask task;
    task.type = (deviceInfo.type == DeviceType::FDM) ? TaskType::FDM : TaskType::UV;
    task.deviceId = deviceInfo.deviceId;
    task.filePath = "/test/print_file." + ((task.type == TaskType::FDM) ? "gcode" : "raw");
    task.fileName = "print_file";
    task.priority = TaskPriority::Normal;
    
    std::string taskId = taskQueue->submitTask(task);
    printSuccess("任务已提交: " + taskId);
    
    // 3. 监控任务执行
    printInfo("步骤3: 监控任务执行（5秒）...");
    for (int i = 0; i < 5; ++i) {
        auto taskInfo = taskQueue->getTask(taskId);
        auto deviceState = deviceManager->getDeviceState(deviceInfo.deviceId);
        
        std::cout << "  [" << (i + 1) << "] "
                  << "任务状态: ";
        switch (taskInfo.status) {
            case TaskStatus::Running: std::cout << "运行中"; break;
            case TaskStatus::Completed: std::cout << "完成"; break;
            default: std::cout << "其他"; break;
        }
        std::cout << ", 设备进度: " << std::fixed << std::setprecision(1)
                  << deviceState.printProgress << "%" << std::endl;
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    printSuccess("完整工作流测试完成");
}

// 交互式菜单
void showMenu() {
    printSeparator("设备管理系统完整测试菜单");
    std::cout << "1. 测试设备发现" << std::endl;
    std::cout << "2. 测试设备管理" << std::endl;
    std::cout << "3. 测试FDM打印处理器" << std::endl;
    std::cout << "4. 测试UV打印处理器" << std::endl;
    std::cout << "5. 测试单设备混合打印" << std::endl;
    std::cout << "6. 测试双设备混合打印" << std::endl;
    std::cout << "7. 测试任务队列" << std::endl;
    std::cout << "8. 测试设备绑定" << std::endl;
    std::cout << "9. 测试设备状态监控" << std::endl;
    std::cout << "10. 测试完整工作流" << std::endl;
    std::cout << "11. 运行所有测试" << std::endl;
    std::cout << "12. 显示设备列表" << std::endl;
    std::cout << "13. 显示任务列表" << std::endl;
    std::cout << "0. 退出" << std::endl;
    std::cout << "\n请选择 (0-13): ";
}

int main(int argc, char* argv[]) {
    std::cout << "\n";
    ColorOutput::setColor(14);
    std::cout << "========================================" << std::endl;
    std::cout << "  设备管理系统 - 完整测试程序" << std::endl;
    std::cout << "  Device Manager Service Test" << std::endl;
    std::cout << "  Version 1.0.0" << std::endl;
    std::cout << "========================================" << std::endl;
    ColorOutput::reset();
    
    try {
        // 初始化所有模块
        printInfo("初始化系统模块...");
        
        // 1. 设备发现
        auto discovery = std::make_shared<DeviceDiscovery>();
        discovery->startScanning();
        
        // 创建测试设备
        createTestDevices(discovery);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        // 2. 设备管理器
        auto deviceManager = std::make_shared<DeviceManager>(discovery);
        deviceManager->initialize();
        deviceManager->startMonitoring();
        
        // 3. 任务队列
        auto taskQueue = std::make_shared<TaskQueue>();
        taskQueue->setTaskExecutor([deviceManager](const PrintTask& task) -> bool {
            auto device = deviceManager->getDevice(task.deviceId);
            if (!device) return false;
            auto future = device->startPrint(task.filePath);
            return future.get();
        });
        taskQueue->start();
        
        // 4. 混合协调器
        auto hybridCoordinator = std::make_shared<HybridCoordinator>(deviceManager, taskQueue);
        
        // 5. 打印处理器
        auto fdmProcessor = std::make_shared<FDMPrintProcessor>(deviceManager);
        auto uvProcessor = std::make_shared<UVPrintProcessor>(deviceManager);
        
        // 6. 设备绑定管理器
        auto bindingManager = std::make_shared<DeviceBindingManager>();
        
        printSuccess("系统初始化完成！\n");
        
        // 交互式菜单
        int choice = -1;
        while (choice != 0) {
            showMenu();
            std::cin >> choice;
            
            switch (choice) {
                case 1:
                    testDeviceDiscovery(discovery);
                    break;
                case 2:
                    testDeviceManager(deviceManager);
                    break;
                case 3:
                    testFDMProcessor(fdmProcessor);
                    break;
                case 4:
                    testUVProcessor(uvProcessor);
                    break;
                case 5:
                    testHybridSingleDevice(hybridCoordinator);
                    break;
                case 6:
                    testHybridDualDevice(hybridCoordinator);
                    break;
                case 7:
                    testTaskQueue(taskQueue, deviceManager);
                    break;
                case 8:
                    testDeviceBinding(bindingManager);
                    break;
                case 9:
                    testDeviceMonitoring(deviceManager);
                    break;
                case 10:
                    testCompleteWorkflow(deviceManager, taskQueue, hybridCoordinator);
                    break;
                case 11:
                    testDeviceDiscovery(discovery);
                    testDeviceManager(deviceManager);
                    testFDMProcessor(fdmProcessor);
                    testUVProcessor(uvProcessor);
                    testHybridSingleDevice(hybridCoordinator);
                    testHybridDualDevice(hybridCoordinator);
                    testTaskQueue(taskQueue, deviceManager);
                    testDeviceBinding(bindingManager);
                    testDeviceMonitoring(deviceManager);
                    testCompleteWorkflow(deviceManager, taskQueue, hybridCoordinator);
                    break;
                case 12: {
                    printSeparator("设备列表");
                    auto devices = deviceManager->getAllDevices();
                    for (const auto& device : devices) {
                        auto info = device->getInfo();
                        printDeviceInfo(info);
                        auto state = device->getState();
                        printDeviceState(state);
                        std::cout << std::endl;
                    }
                    break;
                }
                case 13: {
                    printSeparator("任务列表");
                    auto tasks = taskQueue->getAllTasks();
                    for (const auto& task : tasks) {
                        std::cout << "  任务ID: " << task.taskId << std::endl;
                        std::cout << "  类型: ";
                        switch (task.type) {
                            case TaskType::FDM: std::cout << "FDM"; break;
                            case TaskType::UV: std::cout << "UV"; break;
                            case TaskType::Hybrid: std::cout << "Hybrid"; break;
                        }
                        std::cout << std::endl;
                        std::cout << "  状态: ";
                        switch (task.status) {
                            case TaskStatus::Pending: std::cout << "等待中"; break;
                            case TaskStatus::Queued: std::cout << "已排队"; break;
                            case TaskStatus::Running: std::cout << "运行中"; break;
                            case TaskStatus::Completed: std::cout << "完成"; break;
                            case TaskStatus::Failed: std::cout << "失败"; break;
                            default: std::cout << "其他"; break;
                        }
                        std::cout << std::endl;
                        std::cout << std::endl;
                    }
                    break;
                }
                case 0:
                    printInfo("退出程序...");
                    break;
                default:
                    printError("无效选择，请重试");
                    break;
            }
            
            if (choice != 0) {
                std::cout << "\n按Enter继续...";
                std::cin.ignore();
                std::cin.get();
            }
        }
        
        // 清理
        taskQueue->stop();
        deviceManager->shutdown();
        discovery->stopScanning();
        
        printSuccess("程序已退出");
        
    } catch (const std::exception& e) {
        printError("错误: " + std::string(e.what()));
        return 1;
    }
    
    return 0;
}

