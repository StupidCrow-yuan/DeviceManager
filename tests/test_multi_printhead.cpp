/**
 * @file test_multi_printhead.cpp
 * @brief 多喷头设备测试程序
 * 
 * 测试各种多喷头组合场景：
 * - 纯UV多喷头（CMYKW五色）
 * - 纯FDM多喷头（双色）
 * - Hybrid设备（FDM + UV）
 * - 复杂混合组合（多FDM + 多UV）
 */

#include "device/DeviceManager.h"
#include "device/VirtualDevice.h"
#include "discovery/DeviceDiscovery.h"
#include "queue/TaskQueue.h"
#include "coordinator/HybridCoordinator.h"
#include "coordinator/FDMPrintProcessor.h"
#include "coordinator/UVPrintProcessor.h"
#include "common/types.h"

#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <memory>
#include <vector>

using namespace DeviceManager;

// 颜色输出
#ifdef _WIN32
#include <windows.h>
class ColorOutput {
public:
    static void setColor(int color) {
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, color);
    }
    static void reset() { setColor(7); }
};
#else
class ColorOutput {
public:
    static void setColor(int color) { std::cout << "\033[" << color << "m"; }
    static void reset() { std::cout << "\033[0m"; }
};
#endif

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

void printInfo(const std::string& message) {
    ColorOutput::setColor(11);
    std::cout << "[INFO] " << message << std::endl;
    ColorOutput::reset();
}

void printSuccess(const std::string& message) {
    ColorOutput::setColor(10);
    std::cout << "[SUCCESS] " << message << std::endl;
    ColorOutput::reset();
}

void printError(const std::string& message) {
    ColorOutput::setColor(12);
    std::cout << "[ERROR] " << message << std::endl;
    ColorOutput::reset();
}

// 打印喷头信息
void printPrintheadInfo(const PrintheadInfo& head) {
    std::cout << "  喷头ID: " << head.printheadId << std::endl;
    std::cout << "  名称: " << head.name << std::endl;
    std::cout << "  类型: ";
    switch (head.type) {
        case PrintheadType::FDM: std::cout << "FDM"; break;
        case PrintheadType::UV: std::cout << "UV"; break;
        case PrintheadType::Hybrid: std::cout << "Hybrid"; break;
    }
    std::cout << std::endl;
    std::cout << "  索引: " << head.index << std::endl;
    std::cout << "  激活: " << (head.isActive ? "是" : "否") << std::endl;
    std::cout << "  可用: " << (head.isAvailable ? "是" : "否") << std::endl;
    std::cout << std::endl;
}

// 创建纯UV五色设备
void createUV5ColorDevice(std::shared_ptr<DeviceDiscovery> discovery) {
    printInfo("创建纯UV五色设备...");
    
    DeviceInfo device;
    device.deviceId = "uv_5color_001";
    device.name = "UV 5-Color Printer";
    device.type = DeviceType::UV;
    device.model = "UV-5000";
    device.firmwareVersion = "1.0.0";
    device.ipAddress = "192.168.1.200";
    device.macAddress = "00:11:22:33:44:AA";
    
    discovery->addVirtualDevice(device);
    printSuccess("纯UV五色设备创建完成");
}

// 创建纯FDM双色设备
void createFDM2ColorDevice(std::shared_ptr<DeviceDiscovery> discovery) {
    printInfo("创建纯FDM双色设备...");
    
    DeviceInfo device;
    device.deviceId = "fdm_dual_001";
    device.name = "FDM Dual-Color Printer";
    device.type = DeviceType::FDM;
    device.model = "FDM-2000";
    device.firmwareVersion = "1.0.0";
    device.ipAddress = "192.168.1.201";
    device.macAddress = "00:11:22:33:44:BB";
    
    discovery->addVirtualDevice(device);
    printSuccess("纯FDM双色设备创建完成");
}

// 创建Hybrid设备（FDM + UV）
void createHybridDevice(std::shared_ptr<DeviceDiscovery> discovery) {
    printInfo("创建Hybrid设备（FDM + UV）...");
    
    DeviceInfo device;
    device.deviceId = "hybrid_001";
    device.name = "Hybrid Printer (FDM + UV)";
    device.type = DeviceType::Hybrid;
    device.model = "HYBRID-3000";
    device.firmwareVersion = "1.0.0";
    device.ipAddress = "192.168.1.202";
    device.macAddress = "00:11:22:33:44:CC";
    
    discovery->addVirtualDevice(device);
    printSuccess("Hybrid设备创建完成");
}

// 创建复杂混合设备（多FDM + 多UV）
void createComplexHybridDevice(std::shared_ptr<DeviceDiscovery> discovery) {
    printInfo("创建复杂混合设备（多FDM + 多UV）...");
    
    DeviceInfo device;
    device.deviceId = "hybrid_complex_001";
    device.name = "Complex Hybrid Printer";
    device.type = DeviceType::Hybrid;
    device.model = "HYBRID-5000";
    device.firmwareVersion = "1.0.0";
    device.ipAddress = "192.168.1.203";
    device.macAddress = "00:11:22:33:44:DD";
    
    discovery->addVirtualDevice(device);
    printSuccess("复杂混合设备创建完成");
}

// 测试1：纯UV多喷头（CMYKW）
void testUV5ColorPrinthead(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试1: 纯UV多喷头（CMYKW五色）");
    
    auto device = deviceManager->getDevice("uv_5color_001");
    if (!device) {
        printError("设备不存在");
        return;
    }
    
    // 连接设备
    deviceManager->connectDevice("uv_5color_001");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 获取喷头列表
    auto printheads = device->getPrintheads();
    printInfo("设备喷头数量: " + std::to_string(printheads.size()));
    
    for (const auto& head : printheads) {
        printPrintheadInfo(head);
    }
    
    // 测试喷头切换
    printInfo("测试喷头切换...");
    for (const auto& head : printheads) {
        printInfo("切换到: " + head.name);
        bool success = device->switchPrinthead(head.printheadId);
        if (success) {
            printSuccess("切换成功");
            std::cout << "  当前激活喷头: " << device->getActivePrinthead() << std::endl;
        } else {
            printError("切换失败");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    
    // 测试多喷头GCODE执行
    printInfo("测试多喷头GCODE执行...");
    std::string multiColorGcode = 
        "G28\n"
        "T0\nG1 X10 Y10 E5\n"  // Cyan
        "T1\nG1 X20 Y10 E5\n"  // Magenta
        "T2\nG1 X30 Y10 E5\n"  // Yellow
        "T3\nG1 X40 Y10 E5\n"  // Black
        "T4\nG1 X50 Y10 E5\n"; // White
    
    auto future = device->executeMultiPrintheadGCode(multiColorGcode);
    printInfo("多喷头GCODE已提交，等待完成...");
    
    // 监控进度
    for (int i = 0; i < 5; ++i) {
        double progress = device->getPrintProgress();
        std::cout << "  进度: " << std::fixed << std::setprecision(1) 
                  << progress << "%" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    bool result = future.get();
    if (result) {
        printSuccess("多喷头GCODE执行完成");
    } else {
        printError("多喷头GCODE执行失败");
    }
    
    printSuccess("纯UV多喷头测试完成");
}

// 测试2：纯FDM多喷头（双色）
void testFDM2ColorPrinthead(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试2: 纯FDM多喷头（双色）");
    
    auto device = deviceManager->getDevice("fdm_dual_001");
    if (!device) {
        printError("设备不存在");
        return;
    }
    
    // 连接设备
    deviceManager->connectDevice("fdm_dual_001");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 获取喷头列表
    auto printheads = device->getPrintheads();
    printInfo("设备喷头数量: " + std::to_string(printheads.size()));
    
    for (const auto& head : printheads) {
        printPrintheadInfo(head);
    }
    
    // 测试双色FDM打印
    printInfo("测试双色FDM打印...");
    std::string dualColorGcode = 
        "G28\n"
        "M104 S210\n"  // 设置温度
        "T0\nG1 X10 Y10 E5\n"  // Red
        "T1\nG1 X20 Y10 E5\n"  // Blue
        "T0\nG1 X10 Y20 E5\n"  // Red
        "T1\nG1 X20 Y20 E5\n"; // Blue
    
    auto future = device->executeMultiPrintheadGCode(dualColorGcode);
    printInfo("双色FDM GCODE已提交，等待完成...");
    
    // 监控进度
    for (int i = 0; i < 5; ++i) {
        double progress = device->getPrintProgress();
        std::cout << "  进度: " << std::fixed << std::setprecision(1) 
                  << progress << "%" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    bool result = future.get();
    if (result) {
        printSuccess("双色FDM打印完成");
    } else {
        printError("双色FDM打印失败");
    }
    
    printSuccess("纯FDM多喷头测试完成");
}

// 测试3：Hybrid设备（FDM + UV）
void testHybridDevice(std::shared_ptr<DeviceManager> deviceManager,
                      std::shared_ptr<HybridCoordinator> coordinator) {
    printSeparator("测试3: Hybrid设备（FDM + UV）");
    
    auto device = deviceManager->getDevice("hybrid_001");
    if (!device) {
        printError("设备不存在");
        return;
    }
    
    // 连接设备
    deviceManager->connectDevice("hybrid_001");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 获取喷头列表
    auto printheads = device->getPrintheads();
    printInfo("设备喷头数量: " + std::to_string(printheads.size()));
    
    for (const auto& head : printheads) {
        printPrintheadInfo(head);
    }
    
    // 测试单喷头模式（FDM）
    printInfo("测试单喷头模式（FDM）...");
    auto fdmHead = std::find_if(printheads.begin(), printheads.end(),
        [](const PrintheadInfo& h) { return h.type == PrintheadType::FDM; });
    
    if (fdmHead != printheads.end()) {
        device->switchPrinthead(fdmHead->printheadId);
        printSuccess("切换到FDM喷头");
        std::cout << "  当前激活喷头: " << device->getActivePrinthead() << std::endl;
    }
    
    // 测试单喷头模式（UV）
    printInfo("测试单喷头模式（UV）...");
    auto uvHead = std::find_if(printheads.begin(), printheads.end(),
        [](const PrintheadInfo& h) { return h.type == PrintheadType::UV; });
    
    if (uvHead != printheads.end()) {
        device->switchPrinthead(uvHead->printheadId);
        printSuccess("切换到UV喷头");
        std::cout << "  当前激活喷头: " << device->getActivePrinthead() << std::endl;
    }
    
    // 测试混合打印模式
    printInfo("测试混合打印模式（通过HybridCoordinator）...");
    PrintTask hybridTask;
    hybridTask.type = TaskType::Hybrid;
    hybridTask.printMode = PrintMode::Hybrid;
    hybridTask.hybridParams.mode = HybridPrintMode::SingleDevice;
    hybridTask.hybridParams.hybridDeviceId = "hybrid_001";
    hybridTask.hybridParams.fdmLayerCount = 5;
    hybridTask.hybridParams.uvLayerCount = 3;
    
    bool success = coordinator->executeHybridTask(hybridTask);
    if (success) {
        printSuccess("混合打印任务已提交");
        
        // 监控混合任务状态
        printInfo("监控混合任务状态（10秒）...");
        for (int i = 0; i < 10; ++i) {
            auto state = coordinator->getHybridTaskState(hybridTask.taskId);
            std::cout << "  [" << (i + 1) << "] "
                      << "FDM层: " << state.currentFdmLayer << "/" << state.totalFdmLayers
                      << ", UV层: " << state.currentUvLayer << "/" << state.totalUvLayers
                      << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } else {
        printError("混合打印任务提交失败");
    }
    
    printSuccess("Hybrid设备测试完成");
}

// 测试4：复杂混合组合（多FDM + 多UV）
void testComplexHybridDevice(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试4: 复杂混合组合（多FDM + 多UV）");
    
    auto device = deviceManager->getDevice("hybrid_complex_001");
    if (!device) {
        printError("设备不存在");
        return;
    }
    
    // 连接设备
    deviceManager->connectDevice("hybrid_complex_001");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 获取喷头列表
    auto printheads = device->getPrintheads();
    printInfo("设备喷头数量: " + std::to_string(printheads.size()));
    
    // 分类显示喷头
    std::vector<PrintheadInfo> fdmHeads;
    std::vector<PrintheadInfo> uvHeads;
    
    for (const auto& head : printheads) {
        if (head.type == PrintheadType::FDM) {
            fdmHeads.push_back(head);
        } else if (head.type == PrintheadType::UV) {
            uvHeads.push_back(head);
        }
    }
    
    printInfo("FDM喷头组 (" + std::to_string(fdmHeads.size()) + "个):");
    for (const auto& head : fdmHeads) {
        printPrintheadInfo(head);
    }
    
    printInfo("UV喷头组 (" + std::to_string(uvHeads.size()) + "个):");
    for (const auto& head : uvHeads) {
        printPrintheadInfo(head);
    }
    
    // 测试复杂多喷头GCODE
    printInfo("测试复杂多喷头GCODE执行...");
    std::string complexGcode = 
        "G28\n"
        "M104 S210\n"  // 设置FDM温度
        "T0\nG1 X10 Y10 E5\n"  // FDM Red
        "T1\nG1 X20 Y10 E5\n"  // FDM Blue
        "T2\nG1 X30 Y10 E5\n"  // UV Cyan
        "T3\nG1 X40 Y10 E5\n"  // UV Magenta
        "T4\nG1 X50 Y10 E5\n"; // UV Yellow
    
    auto future = device->executeMultiPrintheadGCode(complexGcode);
    printInfo("复杂多喷头GCODE已提交，等待完成...");
    
    // 监控进度
    for (int i = 0; i < 5; ++i) {
        double progress = device->getPrintProgress();
        std::cout << "  进度: " << std::fixed << std::setprecision(1) 
                  << progress << "%" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    bool result = future.get();
    if (result) {
        printSuccess("复杂多喷头GCODE执行完成");
    } else {
        printError("复杂多喷头GCODE执行失败");
    }
    
    printSuccess("复杂混合组合测试完成");
}

// 测试5：喷头状态监控
void testPrintheadMonitoring(std::shared_ptr<DeviceManager> deviceManager) {
    printSeparator("测试5: 喷头状态监控");
    
    auto devices = deviceManager->getAllDevices();
    
    for (const auto& device : devices) {
        auto info = device->getInfo();
        printInfo("设备: " + info.name + " (" + info.deviceId + ")");
        
        auto printheads = device->getPrintheads();
        std::cout << "  喷头数量: " << printheads.size() << std::endl;
        std::cout << "  当前激活喷头: " << device->getActivePrinthead() << std::endl;
        
        for (const auto& head : printheads) {
            std::cout << "    - " << head.name 
                      << " (ID: " << head.printheadId << ")"
                      << " [激活: " << (head.isActive ? "是" : "否") << "]"
                      << std::endl;
        }
        std::cout << std::endl;
    }
    
    printSuccess("喷头状态监控测试完成");
}

int main(int argc, char* argv[]) {
    std::cout << "\n";
    ColorOutput::setColor(14);
    std::cout << "========================================" << std::endl;
    std::cout << "  多喷头设备测试程序" << std::endl;
    std::cout << "  Multi-Printhead Device Test" << std::endl;
    std::cout << "========================================" << std::endl;
    ColorOutput::reset();
    
    try {
        // 初始化系统
        printInfo("初始化系统模块...");
        
        // 1. 设备发现
        auto discovery = std::make_shared<DeviceDiscovery>();
        discovery->startScanning();
        
        // 创建测试设备
        createUV5ColorDevice(discovery);
        createFDM2ColorDevice(discovery);
        createHybridDevice(discovery);
        createComplexHybridDevice(discovery);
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
        
        printSuccess("系统初始化完成！\n");
        
        // 运行测试
        testUV5ColorPrinthead(deviceManager);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        testFDM2ColorPrinthead(deviceManager);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        testHybridDevice(deviceManager, hybridCoordinator);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        testComplexHybridDevice(deviceManager);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        testPrintheadMonitoring(deviceManager);
        
        // 清理
        taskQueue->stop();
        deviceManager->shutdown();
        discovery->stopScanning();
        
        printSuccess("所有测试完成！");
        
    } catch (const std::exception& e) {
        printError("错误: " + std::string(e.what()));
        return 1;
    }
    
    return 0;
}

