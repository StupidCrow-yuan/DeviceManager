#include "coordinator/HybridCoordinator.h"
#include "device/DeviceManager.h"
#include "queue/TaskQueue.h"
#include "coordinator/FDMPrintProcessor.h"
#include "coordinator/UVPrintProcessor.h"
#include <iostream>
#include <algorithm>
#include <thread>
#include <chrono>

namespace DeviceManager {

HybridCoordinator::HybridCoordinator(
    std::shared_ptr<DeviceManager> deviceManager,
    std::shared_ptr<TaskQueue> taskQueue)
    : m_deviceManager(deviceManager)
    , m_taskQueue(taskQueue)
{
    // 创建FDM和UV打印处理器
    m_fdmProcessor = std::make_shared<FDMPrintProcessor>(deviceManager);
    m_uvProcessor = std::make_shared<UVPrintProcessor>(deviceManager);
    
    // 创建平台传输系统（双设备模式）
    m_transferSystem = std::make_shared<PlatformTransferSystem>();
}

HybridCoordinator::~HybridCoordinator() {
    m_running = false;
    if (m_coordinatorThread.joinable()) {
        m_coordinatorThread.join();
    }
}

bool HybridCoordinator::executeHybridTask(const PrintTask& task) {
    if (task.type != TaskType::Hybrid) {
        return false;
    }
    
    HybridTaskState state;
    state.taskId = task.taskId;
    state.mode = task.hybridParams.mode;
    state.totalFdmLayers = task.hybridParams.fdmLayerCount;
    state.totalUvLayers = task.hybridParams.uvLayerCount;
    state.overallStatus = TaskStatus::Running;
    
    // 根据模式设置设备ID
    if (state.mode == HybridPrintMode::SingleDevice) {
        // 单设备模式：使用hybridDeviceId
        state.hybridDeviceId = task.hybridParams.hybridDeviceId;
        state.fdmDeviceId = state.hybridDeviceId;
        state.uvDeviceId = state.hybridDeviceId;
    } else {
        // 双设备模式：使用fdmDeviceId和uvDeviceId
        state.fdmDeviceId = task.hybridParams.fdmDeviceId;
        state.uvDeviceId = task.hybridParams.uvDeviceId;
    }
    
    {
        std::lock_guard<std::mutex> lock(m_tasksMutex);
        m_hybridTasks[task.taskId] = state;
    }
    
    // 启动协调线程
    if (!m_running) {
        m_running = true;
        m_coordinatorThread = std::thread(&HybridCoordinator::coordinatorLoop, this);
    }
    
    return true;
}

HybridCoordinator::HybridTaskState HybridCoordinator::getHybridTaskState(const std::string& taskId) const {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_hybridTasks.find(taskId);
    if (it != m_hybridTasks.end()) {
        return it->second;
    }
    
    HybridTaskState empty;
    empty.taskId = "";
    return empty;
}

bool HybridCoordinator::pauseHybridTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_hybridTasks.find(taskId);
    if (it == m_hybridTasks.end()) {
        return false;
    }
    
    it->second.overallStatus = TaskStatus::Paused;
    
    // 暂停FDM和UV设备（使用处理器）
    if (!it->second.fdmDeviceId.empty()) {
        m_fdmProcessor->pausePrint(it->second.fdmDeviceId);
    }
    
    if (!it->second.uvDeviceId.empty()) {
        m_uvProcessor->pausePrint(it->second.uvDeviceId);
    }
    
    if (m_stateCallback) {
        m_stateCallback(taskId, it->second);
    }
    
    return true;
}

bool HybridCoordinator::resumeHybridTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_hybridTasks.find(taskId);
    if (it == m_hybridTasks.end()) {
        return false;
    }
    
    it->second.overallStatus = TaskStatus::Running;
    
    // 恢复FDM和UV设备（使用处理器）
    if (!it->second.fdmDeviceId.empty()) {
        m_fdmProcessor->resumePrint(it->second.fdmDeviceId);
    }
    
    if (!it->second.uvDeviceId.empty()) {
        m_uvProcessor->resumePrint(it->second.uvDeviceId);
    }
    
    if (m_stateCallback) {
        m_stateCallback(taskId, it->second);
    }
    
    return true;
}

bool HybridCoordinator::cancelHybridTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_hybridTasks.find(taskId);
    if (it == m_hybridTasks.end()) {
        return false;
    }
    
    it->second.overallStatus = TaskStatus::Cancelled;
    
    // 取消FDM和UV设备（使用处理器）
    if (!it->second.fdmDeviceId.empty()) {
        m_fdmProcessor->cancelPrint(it->second.fdmDeviceId);
    }
    
    if (!it->second.uvDeviceId.empty()) {
        m_uvProcessor->cancelPrint(it->second.uvDeviceId);
    }
    
    m_hybridTasks.erase(it);
    
    return true;
}

void HybridCoordinator::registerStateCallback(
    std::function<void(const std::string&, const HybridTaskState&)> callback) {
    m_stateCallback = callback;
}

void HybridCoordinator::coordinatorLoop() {
    while (m_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        std::vector<std::string> taskIds;
        {
            std::lock_guard<std::mutex> lock(m_tasksMutex);
            for (const auto& pair : m_hybridTasks) {
                if (pair.second.overallStatus == TaskStatus::Running) {
                    taskIds.push_back(pair.first);
                }
            }
        }
        
        for (const auto& taskId : taskIds) {
            processHybridTask(taskId);
        }
    }
}

void HybridCoordinator::processHybridTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_hybridTasks.find(taskId);
    if (it == m_hybridTasks.end()) {
        return;
    }
    
    auto& state = it->second;
    
    // 根据混合打印模式选择处理方式
    if (state.mode == HybridPrintMode::SingleDevice) {
        // 单设备混合打印
        executeHybridSingleDevice(state);
    } else {
        // 双设备混合打印
        executeHybridDualDevice(state);
    }
    
    // 检查是否全部完成
    if (state.currentFdmLayer >= state.totalFdmLayers &&
        state.currentUvLayer >= state.totalUvLayers &&
        !state.fdmPrinting && !state.uvPrinting) {
        state.overallStatus = TaskStatus::Completed;
        m_taskQueue->markTaskCompleted(taskId);
        m_hybridTasks.erase(it);
    }
    
    if (m_stateCallback) {
        m_stateCallback(taskId, state);
    }
}

bool HybridCoordinator::executeFdmLayer(const HybridTaskState& state, int layer) {
    // 使用FDM打印处理器执行打印
    std::string layerFile = "fdm_layer_" + std::to_string(layer) + ".gcode";
    
    std::cout << "[HybridCoordinator] 使用FDM处理器执行打印: " << layerFile << std::endl;
    
    // 调用FDM处理器（使用默认温度）
    return m_fdmProcessor->executePrint(state.fdmDeviceId, layerFile, 60.0, 210.0);
}

bool HybridCoordinator::executeUvLayer(const HybridTaskState& state, int layer) {
    // 使用UV打印处理器执行打印
    std::string layerFile = "uv_layer_" + std::to_string(layer) + ".raw";
    
    std::cout << "[HybridCoordinator] 使用UV处理器执行打印: " << layerFile << std::endl;
    
    // 调用UV处理器（包含平台准备、打印、固化）
    return m_uvProcessor->executePrint(state.uvDeviceId, layerFile, 10.0, 100.0, 5000);
}

// 单设备和双设备混合打印实现
bool HybridCoordinator::executeHybridSingleDevice(HybridTaskState& state) {
    // 单设备混合打印流程
    std::string deviceId = state.hybridDeviceId;
    
    // 阶段1：FDM打印阶段
    if (state.currentFdmLayer < state.totalFdmLayers) {
        if (state.fdmPrinting) {
            double progress = m_fdmProcessor->getPrintProgress(deviceId);
            if (progress >= 100.0) {
                state.fdmPrinting = false;
                state.currentFdmLayer = state.totalFdmLayers;
                std::cout << "[HybridCoordinator] FDM打印完成，准备切换到UV打印头..." << std::endl;
            }
        } else {
            std::cout << "[HybridCoordinator] 切换到FDM打印头..." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            
            std::string layerFile = "fdm_layer_0.gcode";
            if (m_fdmProcessor->executePrint(deviceId, layerFile, 60.0, 210.0)) {
                state.fdmPrinting = true;
            }
        }
    }
    
    // 阶段2：UV打印阶段
    if (state.currentFdmLayer >= state.totalFdmLayers && 
        state.currentUvLayer < state.totalUvLayers) {
        if (state.uvPrinting) {
            double progress = m_uvProcessor->getPrintProgress(deviceId);
            if (progress >= 100.0) {
                state.uvPrinting = false;
                state.currentUvLayer = state.totalUvLayers;
            }
        } else if (!state.fdmPrinting) {
            std::cout << "[HybridCoordinator] 切换到UV打印头..." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            
            std::string layerFile = "uv_layer_0.raw";
            if (m_uvProcessor->executePrint(deviceId, layerFile, 10.0, 100.0, 5000)) {
                state.uvPrinting = true;
            }
        }
    }
    
    return true;
}

bool HybridCoordinator::executeHybridDualDevice(HybridTaskState& state) {
    // 双设备混合打印流程
    
    // 阶段1：FDM打印阶段
    if (state.currentFdmLayer < state.totalFdmLayers) {
        if (state.fdmPrinting) {
            double progress = m_fdmProcessor->getPrintProgress(state.fdmDeviceId);
            if (progress >= 100.0) {
                state.fdmPrinting = false;
                state.currentFdmLayer = state.totalFdmLayers;
                std::cout << "[HybridCoordinator] FDM打印完成，准备传输平台..." << std::endl;
            }
        } else {
            std::string layerFile = "fdm_layer_0.gcode";
            if (m_fdmProcessor->executePrint(state.fdmDeviceId, layerFile, 60.0, 210.0)) {
                state.fdmPrinting = true;
            }
        }
    }
    
    // 阶段2：平台传输
    if (state.currentFdmLayer >= state.totalFdmLayers && 
        state.currentUvLayer < state.totalUvLayers &&
        !state.fdmPrinting && !state.uvPrinting && !state.platformTransferred) {
        if (transferPlatform(state)) {
            state.platformTransferred = true;
        } else {
            return false;
        }
    }
    
    // 阶段3：UV打印阶段
    if (state.currentFdmLayer >= state.totalFdmLayers && 
        state.currentUvLayer < state.totalUvLayers &&
        state.platformTransferred) {
        if (state.uvPrinting) {
            double progress = m_uvProcessor->getPrintProgress(state.uvDeviceId);
            if (progress >= 100.0) {
                state.uvPrinting = false;
                state.currentUvLayer = state.totalUvLayers;
            }
        } else if (!state.fdmPrinting) {
            std::string layerFile = "uv_layer_0.raw";
            if (m_uvProcessor->executePrint(state.uvDeviceId, layerFile, 10.0, 100.0, 5000)) {
                state.uvPrinting = true;
            }
        }
    }
    
    return true;
}

bool HybridCoordinator::transferPlatform(const HybridTaskState& state) {
    if (!m_transferSystem || !m_transferSystem->isAvailable()) {
        std::cerr << "[HybridCoordinator] 平台传输系统不可用" << std::endl;
        return false;
    }
    
    std::cout << "[HybridCoordinator] 开始平台传输..." << std::endl;
    
    if (!m_transferSystem->transferToUV(state.fdmDeviceId, state.uvDeviceId)) {
        std::cerr << "[HybridCoordinator] 平台传输失败" << std::endl;
        return false;
    }
    
    PlatformPosition targetPosition;
    targetPosition.x = 0.0;
    targetPosition.y = 0.0;
    targetPosition.z = 10.0;
    targetPosition.isValid = true;
    
    if (!m_transferSystem->verifyPlatformPosition(state.uvDeviceId, targetPosition)) {
        std::cerr << "[HybridCoordinator] 平台位置验证失败" << std::endl;
        return false;
    }
    
    std::cout << "[HybridCoordinator] 平台传输完成" << std::endl;
    return true;
}

} // namespace DeviceManager

