/**
 * @file example_usage.cpp
 * @brief 设备管理系统使用示例
 * 
 * 本示例演示如何使用设备管理系统的各个模块
 */

#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/DeviceDiscovery.h"
#include "queue/TaskQueue.h"
#include "coordinator/HybridCoordinator.h"
#include "common/types.h"

#include <iostream>
#include <thread>
#include <chrono>

using namespace DeviceManager;

void example1_basic_device_usage() {
    std::cout << "\n=== 示例1: 基本设备使用 ===" << std::endl;
    
    // 创建设备信息
    DeviceInfo deviceInfo;
    deviceInfo.deviceId = "example_fdm_001";
    deviceInfo.name = "Example FDM Printer";
    deviceInfo.type = DeviceType::FDM;
    deviceInfo.model = "FDM-3000";
    deviceInfo.ipAddress = "192.168.1.200";
    
    // 创建虚拟设备
    auto device = std::make_shared<VirtualDevice>(deviceInfo);
    
    // 连接设备
    if (device->connect()) {
        std::cout << "设备连接成功" << std::endl;
    }
    
    // 获取设备状态
    auto state = device->getState();
    std::cout << "设备状态: " << static_cast<int>(state.status) << std::endl;
    
    // 设置温度
    device->setBedTemperature(60.0);
    device->setNozzleTemperature(210.0);
    
    // 预热
    std::cout << "开始预热..." << std::endl;
    auto future = device->preheat(60.0, 210.0);
    future.wait();
    std::cout << "预热完成" << std::endl;
    
    // 断开连接
    device->disconnect();
}

void example2_device_manager() {
    std::cout << "\n=== 示例2: 设备管理器使用 ===" << std::endl;
    
    // 创建设备发现服务
    auto discovery = std::make_shared<DeviceDiscovery>();
    
    // 添加示例设备
    DeviceInfo deviceInfo;
    deviceInfo.deviceId = "example_device_001";
    deviceInfo.name = "Example Device";
    deviceInfo.type = DeviceType::FDM;
    discovery->addVirtualDevice(deviceInfo);
    
    // 创建设备管理器
    auto deviceManager = std::make_shared<DeviceManager>(discovery);
    deviceManager->initialize();
    
    // 获取设备列表
    auto devices = deviceManager->getAllDevices();
    std::cout << "已注册设备数量: " << devices.size() << std::endl;
    
    // 连接设备
    deviceManager->connectDevice("example_device_001");
    
    // 获取设备状态
    auto state = deviceManager->getDeviceState("example_device_001");
    std::cout << "设备状态: " << static_cast<int>(state.status) << std::endl;
    
    deviceManager->shutdown();
}

void example3_task_queue() {
    std::cout << "\n=== 示例3: 任务队列使用 ===" << std::endl;
    
    auto taskQueue = std::make_shared<TaskQueue>();
    
    // 设置任务执行器
    taskQueue->setTaskExecutor([](const PrintTask& task) -> bool {
        std::cout << "执行任务: " << task.taskId << std::endl;
        std::cout << "文件: " << task.fileName << std::endl;
        // 模拟任务执行
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return true;
    });
    
    taskQueue->start();
    
    // 提交任务
    PrintTask task;
    task.type = TaskType::FDM;
    task.deviceId = "fdm_printer_001";
    task.filePath = "/path/to/model.gcode";
    task.fileName = "model.gcode";
    task.priority = TaskPriority::Normal;
    
    std::string taskId = taskQueue->submitTask(task);
    std::cout << "任务已提交: " << taskId << std::endl;
    
    // 等待任务完成
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 获取任务状态
    auto taskInfo = taskQueue->getTask(taskId);
    std::cout << "任务状态: " << static_cast<int>(taskInfo.status) << std::endl;
    
    taskQueue->stop();
}

void example4_state_monitoring() {
    std::cout << "\n=== 示例4: 状态监控 ===" << std::endl;
    
    DeviceInfo deviceInfo;
    deviceInfo.deviceId = "monitored_device";
    deviceInfo.name = "Monitored Device";
    deviceInfo.type = DeviceType::FDM;
    
    auto device = std::make_shared<VirtualDevice>(deviceInfo);
    device->connect();
    
    // 注册状态回调
    device->registerStateCallback([](const std::string& deviceId, const DeviceState& state) {
        std::cout << "[" << deviceId << "] 状态变化: "
                  << "Status=" << static_cast<int>(state.status)
                  << ", Progress=" << state.printProgress << "%"
                  << ", BedTemp=" << state.bedTemperature << "°C"
                  << std::endl;
    });
    
    // 开始监控
    device->startMonitoring();
    
    // 开始打印（模拟）
    device->startPrint("/path/to/model.gcode");
    
    // 监控一段时间
    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    device->stopMonitoring();
    device->disconnect();
}

void example5_hybrid_printing() {
    std::cout << "\n=== 示例5: 混合打印 ===" << std::endl;
    
    // 创建设备发现和管理器
    auto discovery = std::make_shared<DeviceDiscovery>();
    
    DeviceInfo fdmInfo;
    fdmInfo.deviceId = "fdm_001";
    fdmInfo.type = DeviceType::FDM;
    discovery->addVirtualDevice(fdmInfo);
    
    DeviceInfo uvInfo;
    uvInfo.deviceId = "uv_001";
    uvInfo.type = DeviceType::UV;
    discovery->addVirtualDevice(uvInfo);
    
    auto deviceManager = std::make_shared<DeviceManager>(discovery);
    deviceManager->initialize();
    
    auto taskQueue = std::make_shared<TaskQueue>();
    auto hybridCoordinator = std::make_shared<HybridCoordinator>(deviceManager, taskQueue);
    
    // 创建混合任务
    PrintTask hybridTask;
    hybridTask.type = TaskType::Hybrid;
    hybridTask.hybridParams.fdmDeviceId = "fdm_001";
    hybridTask.hybridParams.uvDeviceId = "uv_001";
    hybridTask.hybridParams.fdmLayerCount = 5;
    hybridTask.hybridParams.uvLayerCount = 5;
    
    // 执行混合任务
    std::cout << "开始混合打印任务..." << std::endl;
    hybridCoordinator->executeHybridTask(hybridTask);
    
    // 监控任务状态
    for (int i = 0; i < 10; ++i) {
        auto state = hybridCoordinator->getHybridTaskState(hybridTask.taskId);
        std::cout << "FDM层: " << state.currentFdmLayer << "/" 
                  << state.totalFdmLayers
                  << ", UV层: " << state.currentUvLayer << "/" 
                  << state.totalUvLayers << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    deviceManager->shutdown();
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  设备管理系统使用示例" << std::endl;
    std::cout << "========================================" << std::endl;
    
    try {
        example1_basic_device_usage();
        example2_device_manager();
        example3_task_queue();
        example4_state_monitoring();
        example5_hybrid_printing();
        
        std::cout << "\n所有示例执行完成！" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

