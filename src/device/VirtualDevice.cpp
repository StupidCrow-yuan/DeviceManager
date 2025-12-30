#include "device/VirtualDevice.h"
#include "device/VirtualGCodeParser.h"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <thread>

namespace DeviceManager {

VirtualDevice::VirtualDevice(const DeviceInfo& info)
    : m_info(info)
    , m_rng(std::random_device{}())
{
    m_state.status = DeviceStatus::Offline;
    m_state.timestamp = std::chrono::system_clock::now();
    
    // 根据设备类型初始化状态
    if (m_info.type == DeviceType::UV || m_info.type == DeviceType::Hybrid) {
        m_state.inkLevel = 100.0;
        m_state.curingLampOn = false;
    }
    
    // 初始化喷头
    initializePrintheads();
}

VirtualDevice::~VirtualDevice() {
    disconnect();
    stopMonitoring();
}

DeviceInfo VirtualDevice::getInfo() const {
    return m_info;
}

DeviceState VirtualDevice::getState() const {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    return m_state;
}

DeviceType VirtualDevice::getType() const {
    return m_info.type;
}

bool VirtualDevice::connect() {
    if (m_connected) {
        return true;
    }
    
    // 模拟连接延迟
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    m_connected = true;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Idle;
        m_state.errorCode = ErrorCode::None;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

void VirtualDevice::disconnect() {
    if (!m_connected) {
        return;
    }
    
    cancelPrint();
    m_connected = false;
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Offline;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
}

bool VirtualDevice::isOnline() const {
    return m_connected && m_state.status != DeviceStatus::Offline;
}

std::future<bool> VirtualDevice::startPrint(const std::string& filePath) {
    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();
    
    if (!m_connected) {
        promise->set_value(false);
        return future;
    }
    
    if (m_printing) {
        promise->set_value(false);
        return future;
    }
    
    m_currentFilePath = filePath;
    m_printProgress = 0.0;
    m_currentLayer = 0;
    m_printing = true;
    m_paused = false;
    
    // 解析G-code文件（如果是.gcode文件）
    if (filePath.find(".gcode") != std::string::npos || 
        filePath.find(".GCODE") != std::string::npos) {
        m_currentGCodeInfo = VirtualGCodeParser::parse(filePath);
        m_estimatedTotalTime = m_currentGCodeInfo.estimatedTimeMinutes * 60.0; // 转换为秒
        
        // 根据G-code设置温度
        if (m_currentGCodeInfo.bedTemperature > 0) {
            setBedTemperature(m_currentGCodeInfo.bedTemperature);
        }
        if (m_currentGCodeInfo.nozzleTemperature > 0) {
            setNozzleTemperature(m_currentGCodeInfo.nozzleTemperature);
        }
    } else {
        // 非G-code文件（如.raw），使用默认值
        m_currentGCodeInfo.totalLayers = 100;
        m_currentGCodeInfo.estimatedTimeMinutes = 60.0;
        m_estimatedTotalTime = 3600.0; // 60分钟
    }
    
    m_printStartTime = std::chrono::steady_clock::now();
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Printing;
        m_state.printProgress = 0.0;
        m_state.currentJobId = filePath; // 使用文件路径作为任务ID
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    // 启动模拟线程
    if (!m_simulationThread.joinable()) {
        m_simulationThread = std::thread(&VirtualDevice::simulationLoop, this);
    }
    
    promise->set_value(true);
    return future;
}

bool VirtualDevice::pausePrint() {
    if (!m_printing || m_paused) {
        return false;
    }
    
    m_paused = true;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Paused;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

bool VirtualDevice::resumePrint() {
    if (!m_printing || !m_paused) {
        return false;
    }
    
    m_paused = false;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Printing;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

bool VirtualDevice::cancelPrint() {
    if (!m_printing) {
        return false;
    }
    
    m_printing = false;
    m_paused = false;
    m_printProgress = 0.0;
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Idle;
        m_state.printProgress = 0.0;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

double VirtualDevice::getPrintProgress() const {
    return m_printProgress.load();
}

bool VirtualDevice::setBedTemperature(double temperature) {
    if (!m_connected) {
        return false;
    }
    
    m_targetBedTemp = temperature;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.targetBedTemp = temperature;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

bool VirtualDevice::setNozzleTemperature(double temperature) {
    if (!m_connected) {
        return false;
    }
    
    m_targetNozzleTemp = temperature;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.targetNozzleTemp = temperature;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

std::future<bool> VirtualDevice::preheat(double bedTemp, double nozzleTemp) {
    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();
    
    if (!m_connected) {
        promise->set_value(false);
        return future;
    }
    
    setBedTemperature(bedTemp);
    setNozzleTemperature(nozzleTemp);
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::WarmingUp;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    // 异步预热（模拟）
    std::thread([this, promise, bedTemp, nozzleTemp]() {
        // 模拟预热时间
        auto startTime = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() - startTime < std::chrono::seconds(30)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                simulateTemperature(m_state.bedTemperature, bedTemp);
                simulateTemperature(m_state.nozzleTemperature, nozzleTemp);
            }
            
            // 检查是否达到目标温度（允许±2度误差）
            if (std::abs(m_state.bedTemperature - bedTemp) < 2.0 &&
                std::abs(m_state.nozzleTemperature - nozzleTemp) < 2.0) {
                break;
            }
        }
        
        {
            std::lock_guard<std::mutex> lock(m_stateMutex);
            m_state.status = DeviceStatus::Idle;
            m_state.timestamp = std::chrono::system_clock::now();
        }
        notifyStateChange();
        
        promise->set_value(true);
    }).detach();
    
    return future;
}

bool VirtualDevice::controlCuringLamp(bool on, double intensity) {
    if (m_info.type != DeviceType::UV && m_info.type != DeviceType::Hybrid) {
        return false;
    }
    
    m_curingLampOn = on;
    m_curingLampIntensity = std::clamp(intensity, 0.0, 100.0);
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.curingLampOn = on;
        m_state.curingLampIntensity = m_curingLampIntensity;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

bool VirtualDevice::controlPlatform(bool raised, double height) {
    if (m_info.type != DeviceType::UV && m_info.type != DeviceType::Hybrid) {
        return false;
    }
    
    m_platformRaised = raised;
    if (height > 0.0) {
        m_platformHeight = height;
    }
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.platformRaised = raised;
        m_state.platformHeight = m_platformHeight;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
    
    return true;
}

double VirtualDevice::getInkLevel() const {
    return m_inkLevel.load();
}

void VirtualDevice::registerStateCallback(StateChangeCallback callback) {
    m_stateCallback = callback;
}

void VirtualDevice::startMonitoring() {
    if (m_monitoring) {
        return;
    }
    
    m_monitoring = true;
    m_monitorThread = std::thread(&VirtualDevice::monitorLoop, this);
}

void VirtualDevice::stopMonitoring() {
    if (!m_monitoring) {
        return;
    }
    
    m_monitoring = false;
    if (m_monitorThread.joinable()) {
        m_monitorThread.join();
    }
    if (m_simulationThread.joinable()) {
        m_simulationThread.join();
    }
}

bool VirtualDevice::executeCommand(const std::string& command, const std::map<std::string, std::string>& params) {
    // 扩展命令处理
    if (command == "reset") {
        clearError();
        return true;
    } else if (command == "set_ink_level") {
        auto it = params.find("level");
        if (it != params.end()) {
            double level = std::stod(it->second);
            m_inkLevel = std::clamp(level, 0.0, 100.0);
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                m_state.inkLevel = m_inkLevel;
                m_state.timestamp = std::chrono::system_clock::now();
            }
            notifyStateChange();
            return true;
        }
    }
    return false;
}

void VirtualDevice::simulateError(ErrorCode errorCode) {
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.status = DeviceStatus::Error;
        m_state.errorCode = errorCode;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
}

void VirtualDevice::clearError() {
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        if (m_state.status == DeviceStatus::Error) {
            m_state.status = m_printing ? DeviceStatus::Printing : DeviceStatus::Idle;
        }
        m_state.errorCode = ErrorCode::None;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    notifyStateChange();
}

void VirtualDevice::setSimulationSpeed(double speedMultiplier) {
    m_simulationSpeed = std::max(0.1, speedMultiplier);
}

int VirtualDevice::getCurrentLayer() const {
    return m_currentLayer;
}

double VirtualDevice::getEstimatedRemainingTime() const {
    if (m_estimatedTotalTime <= 0 || !m_printing) {
        return 0.0;
    }
    
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - m_printStartTime
    ).count();
    
    double remaining = (m_estimatedTotalTime / m_simulationSpeed) - elapsed;
    return std::max(0.0, remaining);
}

VirtualGCodeParser::GCodeInfo VirtualDevice::getGCodeInfo() const {
    return m_currentGCodeInfo;
}

void VirtualDevice::monitorLoop() {
    while (m_monitoring) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (!m_connected) {
            continue;
        }
        
        updateState();
        notifyStateChange();
    }
}

void VirtualDevice::simulationLoop() {
    while (m_printing || m_monitoring) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        if (m_printing && !m_paused) {
            simulatePrintProgress();
        }
        
        // 温度模拟
        if (m_info.type == DeviceType::FDM || m_info.type == DeviceType::Hybrid) {
            std::lock_guard<std::mutex> lock(m_stateMutex);
            simulateTemperature(m_state.bedTemperature, m_targetBedTemp);
            simulateTemperature(m_state.nozzleTemperature, m_targetNozzleTemp);
        }
        
        // 墨量消耗模拟（UV打印时）
        if (m_printing && (m_info.type == DeviceType::UV || m_info.type == DeviceType::Hybrid)) {
            double consumption = 0.01 * m_simulationSpeed; // 每100ms消耗0.01%
            double newLevel = std::max(0.0, m_inkLevel.load() - consumption);
            m_inkLevel = newLevel;
            
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                m_state.inkLevel = newLevel;
            }
            
            // 墨量过低时触发错误
            if (newLevel < 5.0 && m_state.errorCode == ErrorCode::None) {
                simulateError(ErrorCode::MaterialEmpty);
            }
        }
    }
}

void VirtualDevice::updateState() {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    m_state.timestamp = std::chrono::system_clock::now();
    m_state.printProgress = m_printProgress;
    m_state.inkLevel = m_inkLevel;
    m_state.curingLampOn = m_curingLampOn;
    m_state.curingLampIntensity = m_curingLampIntensity;
    m_state.platformRaised = m_platformRaised;
    m_state.platformHeight = m_platformHeight;
}

void VirtualDevice::notifyStateChange() {
    if (m_stateCallback) {
        DeviceState state = getState();
        m_stateCallback(m_info.deviceId, state);
    }
}

void VirtualDevice::simulateTemperature(double& current, double target, double rate) {
    double diff = target - current;
    if (std::abs(diff) < 0.1) {
        current = target;
    } else {
        double change = diff * rate * 0.01; // 每100ms的变化
        current += change;
    }
    
    // 添加随机噪声
    current += m_tempNoise(m_rng) * 0.1;
}

void VirtualDevice::simulatePrintProgress() {
    // 基于G-code信息计算进度
    if (m_estimatedTotalTime > 0) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - m_printStartTime
        ).count();
        
        double progress = (elapsed / m_estimatedTotalTime) * 100.0 * m_simulationSpeed;
        progress = std::min(100.0, progress);
        m_printProgress = progress;
        
        // 计算当前层数
        if (m_currentGCodeInfo.totalLayers > 0) {
            m_currentLayer = static_cast<int>((progress / 100.0) * m_currentGCodeInfo.totalLayers);
        }
    } else {
        // 回退到简单线性进度
        double increment = 0.1 * m_simulationSpeed;
        double newProgress = std::min(100.0, m_printProgress.load() + increment);
        m_printProgress = newProgress;
    }
    
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_state.printProgress = m_printProgress;
        m_state.timestamp = std::chrono::system_clock::now();
    }
    
    // 打印完成
    if (m_printProgress >= 100.0) {
        m_printing = false;
        m_currentLayer = m_currentGCodeInfo.totalLayers;
        {
            std::lock_guard<std::mutex> lock(m_stateMutex);
            m_state.status = DeviceStatus::Idle;
            m_state.printProgress = 100.0;
            m_state.timestamp = std::chrono::system_clock::now();
        }
        notifyStateChange();
    }
}

// 多喷头支持实现
void VirtualDevice::initializePrintheads() {
    std::lock_guard<std::mutex> lock(m_printheadsMutex);
    m_printheads.clear();
    
    // 根据设备类型初始化喷头
    if (m_info.type == DeviceType::FDM) {
        // FDM设备：根据设备ID判断是单喷头还是多喷头
        if (m_info.deviceId.find("dual") != std::string::npos) {
            // 双色FDM设备
            PrintheadInfo fdmRed;
            fdmRed.printheadId = m_info.deviceId + "_red";
            fdmRed.name = "FDM Red";
            fdmRed.type = PrintheadType::FDM;
            fdmRed.isActive = true;
            fdmRed.isAvailable = true;
            fdmRed.index = 0;
            m_printheads.push_back(fdmRed);
            
            PrintheadInfo fdmBlue;
            fdmBlue.printheadId = m_info.deviceId + "_blue";
            fdmBlue.name = "FDM Blue";
            fdmBlue.type = PrintheadType::FDM;
            fdmBlue.isActive = false;
            fdmBlue.isAvailable = true;
            fdmBlue.index = 1;
            m_printheads.push_back(fdmBlue);
            
            m_activePrintheadId = fdmRed.printheadId; // 默认激活Red喷头
        } else {
            // 单FDM喷头
            PrintheadInfo fdmHead;
            fdmHead.printheadId = m_info.deviceId + "_fdm_0";
            fdmHead.name = "FDM Printhead";
            fdmHead.type = PrintheadType::FDM;
            fdmHead.isActive = true;
            fdmHead.isAvailable = true;
            fdmHead.index = 0;
            m_printheads.push_back(fdmHead);
            m_activePrintheadId = fdmHead.printheadId;
        }
    } else if (m_info.type == DeviceType::UV) {
        // UV设备：根据设备ID判断是单喷头还是多喷头
        if (m_info.deviceId.find("5color") != std::string::npos) {
            // 五色UV设备（CMYKW）
            PrintheadInfo cyan;
            cyan.printheadId = m_info.deviceId + "_cyan";
            cyan.name = "Cyan";
            cyan.type = PrintheadType::UV;
            cyan.isActive = false;
            cyan.isAvailable = true;
            cyan.index = 0;
            m_printheads.push_back(cyan);
            
            PrintheadInfo magenta;
            magenta.printheadId = m_info.deviceId + "_magenta";
            magenta.name = "Magenta";
            magenta.type = PrintheadType::UV;
            magenta.isActive = false;
            magenta.isAvailable = true;
            magenta.index = 1;
            m_printheads.push_back(magenta);
            
            PrintheadInfo yellow;
            yellow.printheadId = m_info.deviceId + "_yellow";
            yellow.name = "Yellow";
            yellow.type = PrintheadType::UV;
            yellow.isActive = false;
            yellow.isAvailable = true;
            yellow.index = 2;
            m_printheads.push_back(yellow);
            
            PrintheadInfo black;
            black.printheadId = m_info.deviceId + "_black";
            black.name = "Black";
            black.type = PrintheadType::UV;
            black.isActive = false;
            black.isAvailable = true;
            black.index = 3;
            m_printheads.push_back(black);
            
            PrintheadInfo white;
            white.printheadId = m_info.deviceId + "_white";
            white.name = "White";
            white.type = PrintheadType::UV;
            white.isActive = true;
            white.isAvailable = true;
            white.index = 4;
            m_printheads.push_back(white);
            
            m_activePrintheadId = white.printheadId; // 默认激活White喷头
        } else {
            // 单UV喷头
            PrintheadInfo uvHead;
            uvHead.printheadId = m_info.deviceId + "_uv_0";
            uvHead.name = "UV Printhead";
            uvHead.type = PrintheadType::UV;
            uvHead.isActive = true;
            uvHead.isAvailable = true;
            uvHead.index = 0;
            m_printheads.push_back(uvHead);
            m_activePrintheadId = uvHead.printheadId;
        }
    } else if (m_info.type == DeviceType::Hybrid) {
        // Hybrid设备：根据设备ID判断是简单混合还是复杂混合
        if (m_info.deviceId.find("complex") != std::string::npos) {
            // 复杂混合设备：多FDM + 多UV
            // FDM喷头组
            PrintheadInfo fdmRed;
            fdmRed.printheadId = m_info.deviceId + "_fdm_red";
            fdmRed.name = "FDM Red";
            fdmRed.type = PrintheadType::FDM;
            fdmRed.isActive = false;
            fdmRed.isAvailable = true;
            fdmRed.index = 0;
            m_printheads.push_back(fdmRed);
            
            PrintheadInfo fdmBlue;
            fdmBlue.printheadId = m_info.deviceId + "_fdm_blue";
            fdmBlue.name = "FDM Blue";
            fdmBlue.type = PrintheadType::FDM;
            fdmBlue.isActive = false;
            fdmBlue.isAvailable = true;
            fdmBlue.index = 1;
            m_printheads.push_back(fdmBlue);
            
            // UV喷头组（CMYKW）
            PrintheadInfo uvCyan;
            uvCyan.printheadId = m_info.deviceId + "_uv_cyan";
            uvCyan.name = "UV Cyan";
            uvCyan.type = PrintheadType::UV;
            uvCyan.isActive = false;
            uvCyan.isAvailable = true;
            uvCyan.index = 2;
            m_printheads.push_back(uvCyan);
            
            PrintheadInfo uvMagenta;
            uvMagenta.printheadId = m_info.deviceId + "_uv_magenta";
            uvMagenta.name = "UV Magenta";
            uvMagenta.type = PrintheadType::UV;
            uvMagenta.isActive = false;
            uvMagenta.isAvailable = true;
            uvMagenta.index = 3;
            m_printheads.push_back(uvMagenta);
            
            PrintheadInfo uvYellow;
            uvYellow.printheadId = m_info.deviceId + "_uv_yellow";
            uvYellow.name = "UV Yellow";
            uvYellow.type = PrintheadType::UV;
            uvYellow.isActive = false;
            uvYellow.isAvailable = true;
            uvYellow.index = 4;
            m_printheads.push_back(uvYellow);
            
            PrintheadInfo uvBlack;
            uvBlack.printheadId = m_info.deviceId + "_uv_black";
            uvBlack.name = "UV Black";
            uvBlack.type = PrintheadType::UV;
            uvBlack.isActive = false;
            uvBlack.isAvailable = true;
            uvBlack.index = 5;
            m_printheads.push_back(uvBlack);
            
            PrintheadInfo uvWhite;
            uvWhite.printheadId = m_info.deviceId + "_uv_white";
            uvWhite.name = "UV White";
            uvWhite.type = PrintheadType::UV;
            uvWhite.isActive = true;
            uvWhite.isAvailable = true;
            uvWhite.index = 6;
            m_printheads.push_back(uvWhite);
            
            m_activePrintheadId = uvWhite.printheadId; // 默认激活White喷头
        } else {
            // 简单Hybrid设备：FDM + UV双喷头
            PrintheadInfo fdmHead;
            fdmHead.printheadId = m_info.deviceId + "_fdm_0";
            fdmHead.name = "FDM Printhead";
            fdmHead.type = PrintheadType::FDM;
            fdmHead.isActive = false;
            fdmHead.isAvailable = true;
            fdmHead.index = 0;
            m_printheads.push_back(fdmHead);
            
            PrintheadInfo uvHead;
            uvHead.printheadId = m_info.deviceId + "_uv_0";
            uvHead.name = "UV Printhead";
            uvHead.type = PrintheadType::UV;
            uvHead.isActive = true;
            uvHead.isAvailable = true;
            uvHead.index = 1;
            m_printheads.push_back(uvHead);
            m_activePrintheadId = uvHead.printheadId; // 默认激活UV喷头
        }
    }
}

std::vector<PrintheadInfo> VirtualDevice::getPrintheads() const {
    std::lock_guard<std::mutex> lock(m_printheadsMutex);
    return m_printheads;
}

bool VirtualDevice::switchPrinthead(const std::string& printheadId) {
    std::lock_guard<std::mutex> lock(m_printheadsMutex);
    
    // 查找目标喷头
    bool found = false;
    for (auto& head : m_printheads) {
        if (head.printheadId == printheadId) {
            if (!head.isAvailable) {
                return false; // 喷头不可用
            }
            head.isActive = true;
            found = true;
        } else {
            head.isActive = false;
        }
    }
    
    if (found) {
        m_activePrintheadId = printheadId;
        // 模拟切换延迟（2秒）
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        return true;
    }
    
    return false;
}

std::string VirtualDevice::getActivePrinthead() const {
    std::lock_guard<std::mutex> lock(m_printheadsMutex);
    return m_activePrintheadId;
}

std::future<bool> VirtualDevice::executeMultiPrintheadGCode(const std::string& gcode) {
    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();
    
    if (!m_connected) {
        promise->set_value(false);
        return future;
    }
    
    if (m_printing) {
        promise->set_value(false);
        return future;
    }
    
    // 在后台线程中执行多喷头GCODE
    std::thread([this, gcode, promise]() {
        m_printing = true;
        m_paused = false;
        m_printProgress = 0.0;
        
        {
            std::lock_guard<std::mutex> lock(m_stateMutex);
            m_state.status = DeviceStatus::Printing;
            m_state.printProgress = 0.0;
            m_state.timestamp = std::chrono::system_clock::now();
        }
        notifyStateChange();
        
        // 解析GCODE，处理喷头切换指令（T0, T1等）
        std::istringstream iss(gcode);
        std::string line;
        std::string currentPrintheadId = m_activePrintheadId;
        
        while (std::getline(iss, line) && m_printing && !m_paused) {
            // 处理喷头切换指令 T0, T1, T2等
            if (line.find("T") == 0 && line.length() > 1) {
                try {
                    int toolIndex = std::stoi(line.substr(1));
                    // 切换到对应的喷头
                    std::lock_guard<std::mutex> lock(m_printheadsMutex);
                    if (toolIndex >= 0 && toolIndex < static_cast<int>(m_printheads.size())) {
                        switchPrinthead(m_printheads[toolIndex].printheadId);
                    }
                } catch (...) {
                    // 忽略解析错误
                }
            }
            
            // 模拟打印进度
            m_printProgress += 0.1;
            if (m_printProgress > 100.0) {
                m_printProgress = 100.0;
            }
            
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                m_state.printProgress = m_printProgress;
                m_state.timestamp = std::chrono::system_clock::now();
            }
            notifyStateChange();
            
            // 模拟打印延迟
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        if (m_printing && !m_paused) {
            // 打印完成
            m_printProgress = 100.0;
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                m_state.status = DeviceStatus::Idle;
                m_state.printProgress = 100.0;
                m_state.timestamp = std::chrono::system_clock::now();
            }
            notifyStateChange();
            promise->set_value(true);
        } else {
            promise->set_value(false);
        }
        
        m_printing = false;
    }).detach();
    
    return future;
}

} // namespace DeviceManager

