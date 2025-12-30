/**
 * @file test_device_manager.cpp
 * @brief 设备管理系统独立测试程序
 * 
 * 用于测试和验证设备管理系统的各个模块：
 * - 设备发现
 * - 设备管理
 * - 任务队列
 * - 混合打印协调
 * - 设备绑定
 */

#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/DeviceDiscovery.h"
#include "queue/TaskQueue.h"
#include "coordinator/HybridCoordinator.h"
#include "binding/DeviceBindingManager.h"
#include "common/types.h"

#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <memory>
#include <sstream>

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
        setColor(7); // 白色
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
    ColorOutput::setColor(14); // 黄色
    std::cout << "========================================" << std::endl;
    if (!title.empty()) {
        std::cout << "  " << title << std::endl;
        std::cout << "========================================" << std::endl;
    }
    ColorOutput::reset();
}

// 打印信息
void printInfo(const std::string& message) {
    ColorOutput::setColor(11); // 青色
    std::cout << "[INFO] " << message << std::endl;
    ColorOutput::reset();
}

// 打印成功
void printSuccess(const std::string& message) {
    ColorOutput::setColor(10); // 绿色
    std::cout << "[SUCCESS] " << message << std::endl;
    ColorOutput::reset();
}

// 打印错误
void printError(const std::string& message) {
    ColorOutput::setColor(12); // 红色
    std::cout << "[ERROR] " << message << std::endl;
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

// 测试1：设备发现
void testDeviceDiscovery(std::shared_ptr<DeviceDiscovery> discovery) {
    printSeparator("测试1: 设备发现");
    
    // 创建测试设备
    DeviceInfo fdmDevice;
    fdmDevice.deviceId = "test_fdm_001";
    fdmDevice.name = "Test FDM Printer";
    fdmDevice.type = DeviceType::FDM;
    fdmDevice.model = "FDM-3000";
    fdmDevice.ipAddress = "192.168.1.100";
    fdmDevice.macAddress = "00:11:22:33:44:55";
    
    printInfo("添加虚拟设备...");
    discovery->addVirtualDevice(fdmDevice);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    auto devices = discovery->getDiscoveredDevices();
    printSuccess("发现 " + std::to_string(devices.size()) + " 个设备");
    
    for (const auto& device : devices) {
        printDeviceInfo(device);
    }
}

// 测试2：设备管理
void testDeviceManager(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试2: 设备管理");
    
    // 获取所有设备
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
}

// 测试3：设备状态监控
void testDeviceMonitoring(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试3: 设备状态监控");
    
    auto devices = deviceManager->getAllDevices();
    if (devices.empty()) {
        printError("没有设备");
        return;
    }
    
    auto device = devices[0];
    auto deviceInfo = device->getInfo();
    
    printInfo("监控设备: " + deviceInfo.deviceId);
    printInfo("监控5秒，观察状态变化...");
    
    for (int i = 0; i < 5; ++i) {
        auto state = deviceManager->getDeviceState(deviceInfo.deviceId);
        std::cout << "  [" << (i + 1) << "] ";
        printDeviceState(state);
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

// 测试4：任务队列
void testTaskQueue(std::shared_ptr<TaskQueue> taskQueue,
                   std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试4: 任务队列");
    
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
    
    // 提交测试任务
    PrintTask task;
    task.type = TaskType::FDM;
    task.deviceId = "test_fdm_001";
    task.filePath = "/test/model.gcode";
    task.fileName = "model.gcode";
    task.priority = TaskPriority::Normal;
    
    printInfo("提交任务...");
    std::string taskId = taskQueue->submitTask(task);
    printSuccess("任务已提交: " + taskId);
    
    // 等待任务执行
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 获取任务状态
    auto taskInfo = taskQueue->getTask(taskId);
    std::cout << "任务状态: ";
    switch (taskInfo.status) {
        case TaskStatus::Pending: std::cout << "等待中"; break;
        case TaskStatus::Queued: std::cout << "已排队"; break;
        case TaskStatus::Running: std::cout << "运行中"; break;
        case TaskStatus::Paused: std::cout << "暂停"; break;
        case TaskStatus::Completed: std::cout << "完成"; break;
        case TaskStatus::Failed: std::cout << "失败"; break;
        case TaskStatus::Cancelled: std::cout << "取消"; break;
    }
    std::cout << std::endl;
}

// 测试5：设备绑定
void testDeviceBinding(std::shared_ptr<DeviceBindingManager> bindingManager) {
    printSeparator("测试5: 设备绑定");
    
    std::string userId = "user_001";
    std::string deviceId = "test_fdm_001";
    
    printInfo("绑定设备到用户...");
    std::string bindingId = bindingManager->bindDevice(userId, deviceId, "我的打印机");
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
}

// 测试6：混合打印协调
void testHybridCoordinator(std::shared_ptr<HybridCoordinator> coordinator,
                           std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试6: 混合打印协调");
    
    // 创建混合任务
    PrintTask hybridTask;
    hybridTask.type = TaskType::Hybrid;
    hybridTask.printMode = PrintMode::Hybrid;
    hybridTask.hybridParams.fdmDeviceId = "test_fdm_001";
    hybridTask.hybridParams.uvDeviceId = "test_uv_001";
    hybridTask.hybridParams.fdmLayerCount = 5;
    hybridTask.hybridParams.uvLayerCount = 3;
    hybridTask.hybridParams.fdmFirst = true;
    
    printInfo("提交混合打印任务...");
    bool success = coordinator->executeHybridTask(hybridTask);
    if (success) {
        printSuccess("混合任务已提交");
    } else {
        printError("混合任务提交失败");
        return;
    }
    
    // 监控混合任务状态
    printInfo("监控混合任务状态（5秒）...");
    for (int i = 0; i < 5; ++i) {
        auto state = coordinator->getHybridTaskState(hybridTask.taskId);
        std::cout << "  [" << (i + 1) << "] "
                  << "FDM层: " << state.currentFdmLayer << "/" << state.totalFdmLayers
                  << ", UV层: " << state.currentUvLayer << "/" << state.totalUvLayers
                  << ", 状态: ";
        switch (state.overallStatus) {
            case TaskStatus::Pending: std::cout << "等待中"; break;
            case TaskStatus::Running: std::cout << "运行中"; break;
            case TaskStatus::Completed: std::cout << "完成"; break;
            case TaskStatus::Failed: std::cout << "失败"; break;
            default: std::cout << "其他"; break;
        }
        std::cout << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

// 测试7：虚拟设备功能
void testVirtualDevice(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试7: 虚拟设备功能");
    
    auto devices = deviceManager->getAllDevices();
    if (devices.empty()) {
        printError("没有设备");
        return;
    }
    
    auto device = devices[0];
    auto deviceInfo = device->getInfo();
    
    // 测试温度控制（FDM设备）
    if (deviceInfo.type == DeviceType::FDM || deviceInfo.type == DeviceType::Hybrid) {
        printInfo("测试温度控制...");
        device->setBedTemperature(60.0);
        device->setNozzleTemperature(210.0);
        
        std::this_thread::sleep_for(std::chrono::seconds(2));
        auto state = device->getState();
        std::cout << "  热床温度: " << state.bedTemperature << "°C" << std::endl;
        std::cout << "  喷嘴温度: " << state.nozzleTemperature << "°C" << std::endl;
    }
    
    // 测试UV设备控制
    if (deviceInfo.type == DeviceType::UV || deviceInfo.type == DeviceType::Hybrid) {
        printInfo("测试UV设备控制...");
        device->controlCuringLamp(true, 80.0);
        device->controlPlatform(true, 10.0);
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        auto state = device->getState();
        std::cout << "  固化灯: " << (state.curingLampOn ? "开启" : "关闭") << std::endl;
        std::cout << "  平台: " << (state.platformRaised ? "升起" : "降下") << std::endl;
    }
}

// 交互式菜单
void showMenu() {
    printSeparator("设备管理系统测试菜单");
    std::cout << "1. 测试设备发现" << std::endl;
    std::cout << "2. 测试设备管理" << std::endl;
    std::cout << "3. 测试设备状态监控" << std::endl;
    std::cout << "4. 测试任务队列" << std::endl;
    std::cout << "5. 测试设备绑定" << std::endl;
    std::cout << "6. 测试混合打印协调" << std::endl;
    std::cout << "7. 测试虚拟设备功能" << std::endl;
    std::cout << "8. 运行所有测试" << std::endl;
    std::cout << "9. 显示设备列表" << std::endl;
    std::cout << "10. 显示任务列表" << std::endl;
    std::cout << "0. 退出" << std::endl;
    std::cout << "\n请选择 (0-10): ";
}

int main(int argc, char* argv[]) {
    std::cout << "\n";
    ColorOutput::setColor(14);
    std::cout << "========================================" << std::endl;
    std::cout << "  设备管理系统 - 独立测试程序" << std::endl;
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
        DeviceInfo fdmDevice;
        fdmDevice.deviceId = "test_fdm_001";
        fdmDevice.name = "Test FDM Printer";
        fdmDevice.type = DeviceType::FDM;
        fdmDevice.model = "FDM-3000";
        fdmDevice.ipAddress = "192.168.1.100";
        fdmDevice.macAddress = "00:11:22:33:44:55";
        discovery->addVirtualDevice(fdmDevice);
        
        DeviceInfo uvDevice;
        uvDevice.deviceId = "test_uv_001";
        uvDevice.name = "Test UV Printer";
        uvDevice.type = DeviceType::UV;
        uvDevice.model = "UV-2000";
        uvDevice.ipAddress = "192.168.1.101";
        uvDevice.macAddress = "00:11:22:33:44:56";
        discovery->addVirtualDevice(uvDevice);
        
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
        
        // 5. 设备绑定管理器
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
                    testDeviceMonitoring(deviceManager);
                    break;
                case 4:
                    testTaskQueue(taskQueue, deviceManager);
                    break;
                case 5:
                    testDeviceBinding(bindingManager);
                    break;
                case 6:
                    testHybridCoordinator(hybridCoordinator, deviceManager);
                    break;
                case 7:
                    testVirtualDevice(deviceManager);
                    break;
                case 8:
                    testDeviceDiscovery(discovery);
                    testDeviceManager(deviceManager);
                    testDeviceMonitoring(deviceManager);
                    testTaskQueue(taskQueue, deviceManager);
                    testDeviceBinding(bindingManager);
                    testHybridCoordinator(hybridCoordinator, deviceManager);
                    testVirtualDevice(deviceManager);
                    break;
                case 9: {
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
                case 10: {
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

