#include "coordinator/FDMPrintProcessor.h"
#include "device/DeviceManager.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace DeviceManager {

FDMPrintProcessor::FDMPrintProcessor(std::shared_ptr<DeviceManager> deviceManager)
    : m_deviceManager(deviceManager)
{
}

bool FDMPrintProcessor::executePrint(
    const std::string& deviceId,
    const std::string& filePath,
    double bedTemp,
    double nozzleTemp)
{
    // 检查设备状态
    if (!checkDeviceStatus(deviceId)) {
        return false;
    }
    
    // 确保设备已连接
    if (!ensureDeviceConnected(deviceId)) {
        return false;
    }
    
    // 预热设备
    if (!warmUpDevice(deviceId, bedTemp, nozzleTemp)) {
        std::cerr << "[FDMPrintProcessor] 设备预热失败: " << deviceId << std::endl;
        return false;
    }
    
    // 获取设备
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[FDMPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    std::cout << "[FDMPrintProcessor] 开始FDM打印: " << filePath << std::endl;
    
    // 开始打印
    auto future = device->startPrint(filePath);
    bool success = future.get();
    
    if (success) {
        std::cout << "[FDMPrintProcessor] FDM打印任务已启动" << std::endl;
    } else {
        std::cerr << "[FDMPrintProcessor] FDM打印任务启动失败" << std::endl;
    }
    
    return success;
}

bool FDMPrintProcessor::isDeviceReady(const std::string& deviceId) const {
    return checkDeviceStatus(deviceId);
}

bool FDMPrintProcessor::warmUpDevice(
    const std::string& deviceId,
    double bedTemp,
    double nozzleTemp,
    int timeoutMs)
{
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[FDMPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    auto deviceState = device->getState();
    
    // 检查温度是否已经达到
    if (deviceState.bedTemperature >= bedTemp - 2.0 &&
        deviceState.nozzleTemperature >= nozzleTemp - 2.0) {
        std::cout << "[FDMPrintProcessor] 设备已预热完成" << std::endl;
        return true;
    }
    
    std::cout << "[FDMPrintProcessor] 设备预热中..." << std::endl;
    std::cout << "  目标温度 - 热床: " << bedTemp << "°C, 喷嘴: " << nozzleTemp << "°C" << std::endl;
    
    // 设置目标温度
    device->setBedTemperature(bedTemp);
    device->setNozzleTemperature(nozzleTemp);
    
    // 等待温度达到目标
    auto startTime = std::chrono::steady_clock::now();
    while (true) {
        deviceState = device->getState();
        
        if (deviceState.bedTemperature >= bedTemp - 2.0 &&
            deviceState.nozzleTemperature >= nozzleTemp - 2.0) {
            std::cout << "[FDMPrintProcessor] 设备预热完成" << std::endl;
            std::cout << "  当前温度 - 热床: " << deviceState.bedTemperature 
                      << "°C, 喷嘴: " << deviceState.nozzleTemperature << "°C" << std::endl;
            return true;
        }
        
        if (std::chrono::steady_clock::now() - startTime > std::chrono::milliseconds(timeoutMs)) {
            std::cerr << "[FDMPrintProcessor] 设备预热超时" << std::endl;
            return false;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

bool FDMPrintProcessor::pausePrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->pausePrint();
}

bool FDMPrintProcessor::resumePrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->resumePrint();
}

bool FDMPrintProcessor::cancelPrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->cancelPrint();
}

double FDMPrintProcessor::getPrintProgress(const std::string& deviceId) const {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return 0.0;
    }
    return device->getState().printProgress;
}

bool FDMPrintProcessor::waitForCompletion(const std::string& deviceId, int timeoutMs) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    auto startTime = std::chrono::steady_clock::now();
    while (device->getState().printProgress < 100.0) {
        if (std::chrono::steady_clock::now() - startTime > std::chrono::milliseconds(timeoutMs)) {
            std::cerr << "[FDMPrintProcessor] 打印等待超时" << std::endl;
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return true;
}

void FDMPrintProcessor::registerStatusCallback(
    std::function<void(const std::string&, const DeviceState&)> callback)
{
    m_statusCallback = callback;
}

bool FDMPrintProcessor::checkDeviceStatus(const std::string& deviceId) const {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[FDMPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    auto state = device->getState();
    if (state.status == DeviceStatus::Offline || state.status == DeviceStatus::Error) {
        std::cerr << "[FDMPrintProcessor] 设备状态异常: " << static_cast<int>(state.status) << std::endl;
        return false;
    }
    
    return true;
}

bool FDMPrintProcessor::ensureDeviceConnected(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    auto state = device->getState();
    if (state.status == DeviceStatus::Offline) {
        std::cout << "[FDMPrintProcessor] 连接设备: " << deviceId << std::endl;
        if (!device->connect()) {
            std::cerr << "[FDMPrintProcessor] 设备连接失败" << std::endl;
            return false;
        }
    }
    
    return true;
}

} // namespace DeviceManager

