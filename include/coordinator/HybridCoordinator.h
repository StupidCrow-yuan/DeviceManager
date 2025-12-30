#pragma once

#include "../common/types.h"
#include "../queue/TaskQueue.h"
#include "FDMPrintProcessor.h"
#include "UVPrintProcessor.h"
#include "PlatformTransferSystem.h"
#include <memory>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <functional>

namespace DeviceManager {

// 前向声明
class DeviceManager;


/**
 * @brief 混合打印协调器
 * 
 * 负责协调UV和FDM打印机的混合打印任务：
 * 1. 解析混合任务，确定打印顺序
 * 2. 协调FDM和UV的打印顺序
 * 3. 控制固化灯、平台升降等外设
 * 4. 确保打印同步
 */
class HybridCoordinator {
public:
    HybridCoordinator(
        std::shared_ptr<DeviceManager> deviceManager,
        std::shared_ptr<TaskQueue> taskQueue
    );
    ~HybridCoordinator();
    
    /**
     * @brief 执行混合打印任务
     * @param task 混合打印任务
     * @return 是否成功提交
     */
    bool executeHybridTask(const PrintTask& task);
    
    /**
     * @brief 获取当前混合任务状态
     */
    struct HybridTaskState {
        std::string taskId;
        int currentFdmLayer = 0;
        int currentUvLayer = 0;
        int totalFdmLayers = 0;
        int totalUvLayers = 0;
        std::string fdmDeviceId;
        std::string uvDeviceId;
        bool fdmPrinting = false;
        bool uvPrinting = false;
        TaskStatus overallStatus = TaskStatus::Pending;
    };
    
    HybridTaskState getHybridTaskState(const std::string& taskId) const;
    
    /**
     * @brief 暂停混合任务
     */
    bool pauseHybridTask(const std::string& taskId);
    
    /**
     * @brief 恢复混合任务
     */
    bool resumeHybridTask(const std::string& taskId);
    
    /**
     * @brief 取消混合任务
     */
    bool cancelHybridTask(const std::string& taskId);
    
    /**
     * @brief 注册混合任务状态回调
     */
    void registerStateCallback(std::function<void(const std::string& taskId, const HybridTaskState& state)> callback);

private:
    std::shared_ptr<DeviceManager> m_deviceManager;
    std::shared_ptr<TaskQueue> m_taskQueue;
    
    mutable std::mutex m_tasksMutex;
    std::map<std::string, HybridTaskState> m_hybridTasks;
    
    std::atomic<bool> m_running{false};
    std::thread m_coordinatorThread;
    
    std::function<void(const std::string&, const HybridTaskState&)> m_stateCallback;
    
    // 内部方法
    void coordinatorLoop();
    void processHybridTask(const std::string& taskId);
    
    // 打印处理器
    std::shared_ptr<FDMPrintProcessor> m_fdmProcessor;
    std::shared_ptr<UVPrintProcessor> m_uvProcessor;
    
    // 平台传输系统（双设备模式）
    std::shared_ptr<PlatformTransferSystem> m_transferSystem;
    
    // 混合打印步骤（使用处理器）
    bool executeFdmLayer(const HybridTaskState& state, int layer);
    bool executeUvLayer(const HybridTaskState& state, int layer);
    
    // 单设备混合打印
    bool executeHybridSingleDevice(HybridTaskState& state);
    
    // 双设备混合打印
    bool executeHybridDualDevice(HybridTaskState& state);
    
    // 平台传输（双设备模式）
    bool transferPlatform(const HybridTaskState& state);
};

} // namespace DeviceManager

