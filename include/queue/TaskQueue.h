#pragma once

#include "../common/types.h"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <map>
#include <functional>

namespace DeviceManager {

// 任务状态变化回调
using TaskStatusCallback = std::function<void(const PrintTask& task)>;

/**
 * @brief 任务队列管理器
 * 
 * 功能：
 * 1. 任务排队（支持优先级）
 * 2. 任务执行（单设备多任务、多设备）
 * 3. 任务控制（暂停/恢复/取消）
 * 4. 失败重试
 */
class TaskQueue {
public:
    TaskQueue();
    ~TaskQueue();
    
    /**
     * @brief 提交任务
     * @param task 任务信息
     * @return 任务ID
     */
    std::string submitTask(const PrintTask& task);
    
    /**
     * @brief 获取任务
     */
    PrintTask getTask(const std::string& taskId) const;
    
    /**
     * @brief 获取所有任务
     */
    std::vector<PrintTask> getAllTasks() const;
    
    /**
     * @brief 获取设备任务队列
     */
    std::vector<PrintTask> getDeviceTasks(const std::string& deviceId) const;
    
    /**
     * @brief 暂停任务
     */
    bool pauseTask(const std::string& taskId);
    
    /**
     * @brief 恢复任务
     */
    bool resumeTask(const std::string& taskId);
    
    /**
     * @brief 取消任务
     */
    bool cancelTask(const std::string& taskId);
    
    /**
     * @brief 删除任务
     */
    bool removeTask(const std::string& taskId);
    
    /**
     * @brief 获取下一个待执行的任务
     * @param deviceId 设备ID（可选，为空则返回任意设备的任务）
     */
    PrintTask getNextTask(const std::string& deviceId = "");
    
    /**
     * @brief 标记任务完成
     */
    void markTaskCompleted(const std::string& taskId);
    
    /**
     * @brief 标记任务失败
     */
    void markTaskFailed(const std::string& taskId, const std::string& errorMessage);
    
    /**
     * @brief 注册任务状态回调
     */
    void registerStatusCallback(TaskStatusCallback callback);
    
    /**
     * @brief 开始任务处理
     */
    void start();
    
    /**
     * @brief 停止任务处理
     */
    void stop();
    
    /**
     * @brief 设置任务执行器（由外部提供）
     */
    void setTaskExecutor(std::function<bool(const PrintTask&)> executor);
    
    /**
     * @brief 提交批次任务
     * @param tasks 任务列表
     * @return 批次ID，失败返回空字符串
     */
    std::string submitBatch(const std::vector<PrintTask>& tasks);
    
    /**
     * @brief 获取批次任务
     */
    std::vector<PrintTask> getBatchTasks(const std::string& batchId) const;
    
    /**
     * @brief 检查是否可以启动新批次
     */
    bool canStartNewBatch() const;
    
    /**
     * @brief 设置批次管理器
     */
    void setBatchManager(std::shared_ptr<class BatchManager> batchManager);
    
    /**
     * @brief 设置电源管理器
     */
    void setPowerManager(std::shared_ptr<class PowerManager> powerManager);

private:
    mutable std::mutex m_tasksMutex;
    std::map<std::string, PrintTask> m_allTasks; // 所有任务（包括已完成）
    
    // 按设备分组的任务队列（使用优先级队列）
    struct TaskComparator {
        bool operator()(const PrintTask& a, const PrintTask& b) {
            // 优先级高的在前，同优先级按创建时间排序
            if (a.priority != b.priority) {
                return static_cast<int>(a.priority) < static_cast<int>(b.priority);
            }
            return a.createdAt > b.createdAt;
        }
    };
    
    std::map<std::string, std::priority_queue<PrintTask, std::vector<PrintTask>, TaskComparator>> m_deviceQueues;
    
    // 正在执行的任务
    std::map<std::string, std::string> m_runningTasks; // deviceId -> taskId
    
    std::atomic<bool> m_running{false};
    std::thread m_processThread;
    
    TaskStatusCallback m_statusCallback;
    std::function<bool(const PrintTask&)> m_taskExecutor;
    
    // 内部方法
    void processLoop();
    void notifyTaskStatus(const PrintTask& task);
    bool shouldRetry(const PrintTask& task);
    void retryTask(PrintTask& task);
    std::string generateTaskId();
};

} // namespace DeviceManager

