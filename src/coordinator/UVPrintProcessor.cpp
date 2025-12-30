#include "coordinator/UVPrintProcessor.h"
#include "device/DeviceManager.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace DeviceManager {

UVPrintProcessor::UVPrintProcessor(std::shared_ptr<DeviceManager> deviceManager)
    : m_deviceManager(deviceManager)
{
}

bool UVPrintProcessor::executePrint(
    const std::string& deviceId,
    const std::string& filePath,
    double platformHeight,
    double curingIntensity,
    int curingTimeMs)
{
    // 检查设备状态
    if (!checkDeviceStatus(deviceId)) {
        return false;
    }
    
    // 确保设备已连接
    if (!ensureDeviceConnected(deviceId)) {
        return false;
    }
    
    // 检查墨量
    if (!checkInkLevel(deviceId)) {
        std::cerr << "[UVPrintProcessor] 墨量不足，无法打印" << std::endl;
        return false;
    }
    
    // 准备平台
    if (!preparePlatform(deviceId, platformHeight)) {
        std::cerr << "[UVPrintProcessor] 平台准备失败" << std::endl;
        return false;
    }
    
    // 获取设备
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[UVPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    std::cout << "[UVPrintProcessor] 开始UV打印: " << filePath << std::endl;
    
    // 开始打印
    auto future = device->startPrint(filePath);
    bool success = future.get();
    
    if (success) {
        std::cout << "[UVPrintProcessor] UV打印任务已启动" << std::endl;
        
        // 等待打印完成
        if (waitForCompletion(deviceId)) {
            // 打印完成后固化
            std::cout << "[UVPrintProcessor] UV打印完成，开始固化..." << std::endl;
            activateCuringLamp(deviceId, curingIntensity, curingTimeMs);
            std::cout << "[UVPrintProcessor] UV固化完成" << std::endl;
        } else {
            std::cerr << "[UVPrintProcessor] UV打印等待超时" << std::endl;
            success = false;
        }
    } else {
        std::cerr << "[UVPrintProcessor] UV打印任务启动失败" << std::endl;
    }
    
    return success;
}

bool UVPrintProcessor::isDeviceReady(const std::string& deviceId) const {
    return checkDeviceStatus(deviceId) && checkInkLevel(deviceId);
}

bool UVPrintProcessor::checkInkLevel(const std::string& deviceId, double minInkLevel) const {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    auto state = device->getState();
    
    // 检查总墨量
    if (state.inkLevel < minInkLevel) {
        std::cerr << "[UVPrintProcessor] UV设备总墨量不足: " << state.inkLevel << "%" << std::endl;
        return false;
    }
    
    // 检查各颜色墨量
    bool hasLowInk = false;
    for (const auto& [color, level] : state.colorInkLevels) {
        if (level < minInkLevel) {
            std::cerr << "[UVPrintProcessor] UV设备 " << color << " 颜色墨量不足: " << level << "%" << std::endl;
            hasLowInk = true;
        }
    }
    
    if (hasLowInk) {
        return false;
    }
    
    return true;
}

bool UVPrintProcessor::preparePlatform(
    const std::string& deviceId,
    double height,
    int timeoutMs)
{
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[UVPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    std::cout << "[UVPrintProcessor] 准备UV平台，高度: " << height << "mm" << std::endl;
    
    // 升起平台
    bool success = device->controlPlatform(true, height);
    
    if (success) {
        // 等待平台到位
        auto startTime = std::chrono::steady_clock::now();
        while (true) {
            auto state = device->getState();
            if (state.platformRaised && std::abs(state.platformHeight - height) < 0.5) {
                std::cout << "[UVPrintProcessor] UV平台已就位" << std::endl;
                break;
            }
            
            if (std::chrono::steady_clock::now() - startTime > std::chrono::milliseconds(timeoutMs)) {
                std::cerr << "[UVPrintProcessor] UV平台准备超时" << std::endl;
                return false;
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } else {
        std::cerr << "[UVPrintProcessor] UV平台控制失败" << std::endl;
    }
    
    return success;
}

bool UVPrintProcessor::activateCuringLamp(
    const std::string& deviceId,
    double intensity,
    int durationMs)
{
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[UVPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    std::cout << "[UVPrintProcessor] 激活固化灯，强度: " << intensity << "%, 时长: " << durationMs << "ms" << std::endl;
    
    // 开启固化灯
    if (!device->controlCuringLamp(true, intensity)) {
        std::cerr << "[UVPrintProcessor] 固化灯开启失败" << std::endl;
        return false;
    }
    
    // 验证固化灯已开启
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    auto state = device->getState();
    if (!state.curingLampOn) {
        std::cerr << "[UVPrintProcessor] 固化灯未成功开启" << std::endl;
        return false;
    }
    
    // 等待固化时间
    std::this_thread::sleep_for(std::chrono::milliseconds(durationMs));
    
    // 关闭固化灯
    if (!device->controlCuringLamp(false, 0.0)) {
        std::cerr << "[UVPrintProcessor] 固化灯关闭失败" << std::endl;
        return false;
    }
    
    std::cout << "[UVPrintProcessor] 固化完成" << std::endl;
    
    return true;
}

bool UVPrintProcessor::pausePrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->pausePrint();
}

bool UVPrintProcessor::resumePrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->resumePrint();
}

bool UVPrintProcessor::cancelPrint(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    return device->cancelPrint();
}

double UVPrintProcessor::getPrintProgress(const std::string& deviceId) const {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return 0.0;
    }
    return device->getState().printProgress;
}

bool UVPrintProcessor::waitForCompletion(const std::string& deviceId, int timeoutMs) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    auto startTime = std::chrono::steady_clock::now();
    while (device->getState().printProgress < 100.0) {
        if (std::chrono::steady_clock::now() - startTime > std::chrono::milliseconds(timeoutMs)) {
            std::cerr << "[UVPrintProcessor] 打印等待超时" << std::endl;
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return true;
}

void UVPrintProcessor::registerStatusCallback(
    std::function<void(const std::string&, const DeviceState&)> callback)
{
    m_statusCallback = callback;
}

bool UVPrintProcessor::checkDeviceStatus(const std::string& deviceId) const {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        std::cerr << "[UVPrintProcessor] 设备不存在: " << deviceId << std::endl;
        return false;
    }
    
    auto state = device->getState();
    if (state.status == DeviceStatus::Offline || state.status == DeviceStatus::Error) {
        std::cerr << "[UVPrintProcessor] 设备状态异常: " << static_cast<int>(state.status) << std::endl;
        return false;
    }
    
    return true;
}

bool UVPrintProcessor::ensureDeviceConnected(const std::string& deviceId) {
    auto device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        return false;
    }
    
    auto state = device->getState();
    if (state.status == DeviceStatus::Offline) {
        std::cout << "[UVPrintProcessor] 连接设备: " << deviceId << std::endl;
        if (!device->connect()) {
            std::cerr << "[UVPrintProcessor] 设备连接失败" << std::endl;
            return false;
        }
    }
    
    return true;
}

} // namespace DeviceManager

