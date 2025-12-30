#include "queue/TaskQueue.h"
#include "batch/BatchManager.h"
#include "power/PowerManager.h"
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <set>

namespace DeviceManager {

TaskQueue::TaskQueue() {
}

TaskQueue::~TaskQueue() {
    stop();
}

std::string TaskQueue::submitTask(const PrintTask& task) {
    PrintTask newTask = task;
    
    // 生成任务ID（如果未提供）
    if (newTask.taskId.empty()) {
        newTask.taskId = generateTaskId();
    }
    
    // 设置创建时间
    if (newTask.createdAt.time_since_epoch().count() == 0) {
        newTask.createdAt = std::chrono::system_clock::now();
    }
    
    newTask.status = TaskStatus::Queued;
    
    {
        std::lock_guard<std::mutex> lock(m_tasksMutex);
        
        // 添加到所有任务列表
        m_allTasks[newTask.taskId] = newTask;
        
        // 添加到设备队列
        if (newTask.type == TaskType::Hybrid && !newTask.deviceIds.empty()) {
            // 混合任务需要添加到多个设备队列
            for (const auto& deviceId : newTask.deviceIds) {
                // 注意：混合任务需要特殊处理，这里简化处理
                // 实际应该由混合协调器管理
            }
        } else {
            std::string targetDevice = newTask.deviceId;
            if (targetDevice.empty() && !newTask.deviceIds.empty()) {
                targetDevice = newTask.deviceIds[0];
            }
            
            if (!targetDevice.empty()) {
                m_deviceQueues[targetDevice].push(newTask);
            }
        }
    }
    
    notifyTaskStatus(newTask);
    return newTask.taskId;
}

PrintTask TaskQueue::getTask(const std::string& taskId) const {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it != m_allTasks.end()) {
        return it->second;
    }
    
    PrintTask emptyTask;
    emptyTask.taskId = "";
    return emptyTask;
}

std::vector<PrintTask> TaskQueue::getAllTasks() const {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    std::vector<PrintTask> tasks;
    tasks.reserve(m_allTasks.size());
    
    for (const auto& pair : m_allTasks) {
        tasks.push_back(pair.second);
    }
    
    return tasks;
}

std::vector<PrintTask> TaskQueue::getDeviceTasks(const std::string& deviceId) const {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    std::vector<PrintTask> tasks;
    
    // 从队列中获取（需要复制，因为priority_queue不支持遍历）
    auto queueIt = m_deviceQueues.find(deviceId);
    if (queueIt != m_deviceQueues.end()) {
        auto queue = queueIt->second;
        while (!queue.empty()) {
            tasks.push_back(queue.top());
            queue.pop();
        }
    }
    
    // 从所有任务中筛选该设备的任务
    std::set<std::string> addedTaskIds;
    for (const auto& pair : m_allTasks) {
        const auto& task = pair.second;
        if (task.deviceId == deviceId || 
            std::find(task.deviceIds.begin(), task.deviceIds.end(), deviceId) != task.deviceIds.end()) {
            if (addedTaskIds.find(task.taskId) == addedTaskIds.end()) {
                tasks.push_back(task);
                addedTaskIds.insert(task.taskId);
            }
        }
    }
    
    return tasks;
}

bool TaskQueue::pauseTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return false;
    }
    
    auto& task = it->second;
    if (task.status == TaskStatus::Running) {
        task.status = TaskStatus::Paused;
        notifyTaskStatus(task);
        return true;
    }
    
    return false;
}

bool TaskQueue::resumeTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return false;
    }
    
    auto& task = it->second;
    if (task.status == TaskStatus::Paused) {
        task.status = TaskStatus::Queued;
        notifyTaskStatus(task);
        return true;
    }
    
    return false;
}

bool TaskQueue::cancelTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return false;
    }
    
    auto& task = it->second;
    if (task.status == TaskStatus::Running || 
        task.status == TaskStatus::Queued ||
        task.status == TaskStatus::Paused) {
        task.status = TaskStatus::Cancelled;
        task.completedAt = std::chrono::system_clock::now();
        notifyTaskStatus(task);
        return true;
    }
    
    return false;
}

bool TaskQueue::removeTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return false;
    }
    
    // 只能删除已完成、失败或取消的任务
    const auto& task = it->second;
    if (task.status == TaskStatus::Completed ||
        task.status == TaskStatus::Failed ||
        task.status == TaskStatus::Cancelled) {
        m_allTasks.erase(it);
        return true;
    }
    
    return false;
}

PrintTask TaskQueue::getNextTask(const std::string& deviceId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    // 如果指定了设备ID
    if (!deviceId.empty()) {
        auto queueIt = m_deviceQueues.find(deviceId);
        if (queueIt != m_deviceQueues.end() && !queueIt->second.empty()) {
            // 检查设备是否已有正在执行的任务
            auto runningIt = m_runningTasks.find(deviceId);
            if (runningIt == m_runningTasks.end()) {
                auto task = queueIt->second.top();
                queueIt->second.pop();
                
                // 更新任务状态
                auto& allTask = m_allTasks[task.taskId];
                allTask.status = TaskStatus::Running;
                allTask.startedAt = std::chrono::system_clock::now();
                m_runningTasks[deviceId] = task.taskId;
                
                notifyTaskStatus(allTask);
                return allTask;
            }
        }
    } else {
        // 返回任意设备的任务
        for (auto& pair : m_deviceQueues) {
            if (!pair.second.empty()) {
                auto runningIt = m_runningTasks.find(pair.first);
                if (runningIt == m_runningTasks.end()) {
                    auto task = pair.second.top();
                    pair.second.pop();
                    
                    auto& allTask = m_allTasks[task.taskId];
                    allTask.status = TaskStatus::Running;
                    allTask.startedAt = std::chrono::system_clock::now();
                    m_runningTasks[pair.first] = task.taskId;
                    
                    notifyTaskStatus(allTask);
                    return allTask;
                }
            }
        }
    }
    
    PrintTask emptyTask;
    emptyTask.taskId = "";
    return emptyTask;
}

void TaskQueue::markTaskCompleted(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return;
    }
    
    auto& task = it->second;
    task.status = TaskStatus::Completed;
    task.completedAt = std::chrono::system_clock::now();
    
    // 从运行任务中移除
    for (auto runningIt = m_runningTasks.begin(); runningIt != m_runningTasks.end();) {
        if (runningIt->second == taskId) {
            runningIt = m_runningTasks.erase(runningIt);
            break;
        } else {
            ++runningIt;
        }
    }
    
    notifyTaskStatus(task);
}

void TaskQueue::markTaskFailed(const std::string& taskId, const std::string& errorMessage) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    auto it = m_allTasks.find(taskId);
    if (it == m_allTasks.end()) {
        return;
    }
    
    auto& task = it->second;
    task.errorMessage = errorMessage;
    task.completedAt = std::chrono::system_clock::now();
    
    // 检查是否需要重试
    if (shouldRetry(task)) {
        retryTask(task);
    } else {
        task.status = TaskStatus::Failed;
        
        // 从运行任务中移除
        for (auto runningIt = m_runningTasks.begin(); runningIt != m_runningTasks.end();) {
            if (runningIt->second == taskId) {
                runningIt = m_runningTasks.erase(runningIt);
                break;
            } else {
                ++runningIt;
            }
        }
    }
    
    notifyTaskStatus(task);
}

void TaskQueue::registerStatusCallback(TaskStatusCallback callback) {
    m_statusCallback = callback;
}

void TaskQueue::start() {
    if (m_running) {
        return;
    }
    
    m_running = true;
    m_processThread = std::thread(&TaskQueue::processLoop, this);
}

void TaskQueue::stop() {
    if (!m_running) {
        return;
    }
    
    m_running = false;
    if (m_processThread.joinable()) {
        m_processThread.join();
    }
}

void TaskQueue::setTaskExecutor(std::function<bool(const PrintTask&)> executor) {
    m_taskExecutor = executor;
}

void TaskQueue::processLoop() {
    while (m_running) {
        if (m_taskExecutor) {
            // 获取下一个任务
            PrintTask task = getNextTask();
            if (!task.taskId.empty()) {
                // 执行任务
                bool success = m_taskExecutor(task);
                if (success) {
                    markTaskCompleted(task.taskId);
                } else {
                    markTaskFailed(task.taskId, "Task execution failed");
                }
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void TaskQueue::notifyTaskStatus(const PrintTask& task) {
    if (m_statusCallback) {
        m_statusCallback(task);
    }
}

bool TaskQueue::shouldRetry(const PrintTask& task) {
    return task.retryCount < task.maxRetries && 
           task.status == TaskStatus::Failed;
}

void TaskQueue::retryTask(PrintTask& task) {
    task.retryCount++;
    task.status = TaskStatus::Queued;
    task.errorMessage.clear();
    task.startedAt = std::chrono::system_clock::time_point();
    
    // 重新加入队列
    std::string targetDevice = task.deviceId;
    if (targetDevice.empty() && !task.deviceIds.empty()) {
        targetDevice = task.deviceIds[0];
    }
    
    if (!targetDevice.empty()) {
        m_deviceQueues[targetDevice].push(task);
    }
}

std::string TaskQueue::generateTaskId() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << "task_" << std::put_time(std::localtime(&time_t), "%Y%m%d%H%M%S")
       << "_" << std::setfill('0') << std::setw(3) << ms.count();
    
    // 添加随机数确保唯一性
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);
    ss << "_" << dis(gen);
    
    return ss.str();
}

std::string TaskQueue::submitBatch(const std::vector<PrintTask>& tasks) {
    if (tasks.empty() || !m_batchManager) {
        return "";
    }
    
    // 收集设备ID和任务ID
    std::vector<std::string> deviceIds;
    std::vector<std::string> taskIds;
    
    for (const auto& task : tasks) {
        std::string taskId = submitTask(task);
        if (!taskId.empty()) {
            taskIds.push_back(taskId);
            
            // 收集设备ID
            if (!task.deviceId.empty()) {
                if (std::find(deviceIds.begin(), deviceIds.end(), task.deviceId) == deviceIds.end()) {
                    deviceIds.push_back(task.deviceId);
                }
            }
            for (const auto& did : task.deviceIds) {
                if (std::find(deviceIds.begin(), deviceIds.end(), did) == deviceIds.end()) {
                    deviceIds.push_back(did);
                }
            }
        }
    }
    
    if (taskIds.empty()) {
        return "";
    }
    
    // 创建批次
    std::string batchId = m_batchManager->createBatch(deviceIds, taskIds);
    
    if (!batchId.empty()) {
        std::lock_guard<std::mutex> lock(m_tasksMutex);
        m_batchTasks[batchId] = taskIds;
    }
    
    return batchId;
}

std::vector<PrintTask> TaskQueue::getBatchTasks(const std::string& batchId) const {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    
    std::vector<PrintTask> tasks;
    
    auto it = m_batchTasks.find(batchId);
    if (it != m_batchTasks.end()) {
        for (const auto& taskId : it->second) {
            auto taskIt = m_allTasks.find(taskId);
            if (taskIt != m_allTasks.end()) {
                tasks.push_back(taskIt->second);
            }
        }
    }
    
    return tasks;
}

bool TaskQueue::canStartNewBatch() const {
    if (!m_batchManager) {
        return true; // 如果没有批次管理器，允许启动
    }
    
    return m_batchManager->canStartNewBatch();
}

void TaskQueue::setBatchManager(std::shared_ptr<BatchManager> batchManager) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    m_batchManager = batchManager;
}

void TaskQueue::setPowerManager(std::shared_ptr<PowerManager> powerManager) {
    std::lock_guard<std::mutex> lock(m_tasksMutex);
    m_powerManager = powerManager;
}

} // namespace DeviceManager

