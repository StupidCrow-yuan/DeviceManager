#pragma once

#include "../common/types.h"
#include <memory>
#include <map>
#include <vector>
#include <mutex>
#include <chrono>
#include <string>

namespace DeviceManager {

/**
 * @brief 批次管理器
 * 
 * 负责管理多设备批量打印的批次：
 * 1. 批次创建和调度
 * 2. 批次间隔控制
 * 3. 设备数量限制
 * 4. 批次状态管理
 */
class BatchManager {
public:
    BatchManager();
    ~BatchManager();
    
    /**
     * @brief 设置批次配置
     */
    void setConfig(const BatchConfig& config);
    
    /**
     * @brief 获取批次配置
     */
    BatchConfig getConfig() const;
    
    /**
     * @brief 创建批次
     * @param deviceIds 设备ID列表
     * @param taskIds 任务ID列表
     * @return 批次ID，失败返回空字符串
     */
    std::string createBatch(
        const std::vector<std::string>& deviceIds,
        const std::vector<std::string>& taskIds
    );
    
    /**
     * @brief 检查是否可以启动新批次
     * @return 是否可以启动
     */
    bool canStartNewBatch() const;
    
    /**
     * @brief 启动批次
     * @param batchId 批次ID
     * @return 是否成功
     */
    bool startBatch(const std::string& batchId);
    
    /**
     * @brief 完成批次
     * @param batchId 批次ID
     */
    void completeBatch(const std::string& batchId);
    
    /**
     * @brief 失败批次
     * @param batchId 批次ID
     * @param errorMessage 错误信息
     */
    void failBatch(const std::string& batchId, const std::string& errorMessage);
    
    /**
     * @brief 获取批次信息
     */
    BatchInfo getBatchInfo(const std::string& batchId) const;
    
    /**
     * @brief 获取所有批次
     */
    std::vector<BatchInfo> getAllBatches() const;
    
    /**
     * @brief 获取当前运行的批次
     */
    std::vector<BatchInfo> getRunningBatches() const;
    
    /**
     * @brief 检查批次间隔
     * @return 是否可以启动下一个批次
     */
    bool canStartNextBatch() const;
    
    /**
     * @brief 获取当前运行的设备数量
     */
    int getCurrentRunningDeviceCount() const;
    
    /**
     * @brief 检查设备数量限制
     * @param deviceIds 设备ID列表
     * @return 是否超过限制
     */
    bool checkDeviceCount(const std::vector<std::string>& deviceIds) const;

private:
    BatchConfig m_config;
    mutable std::mutex m_mutex;
    std::map<std::string, BatchInfo> m_batches;
    std::map<std::string, std::chrono::system_clock::time_point> m_batchCompletionTimes;
    
    std::string generateBatchId();
    int countRunningDevices() const;
};

} // namespace DeviceManager

