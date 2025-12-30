#include "batch/BatchManager.h"
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>

namespace DeviceManager {

BatchManager::BatchManager() {
    // 默认配置
    m_config.maxConcurrentDevices = 3;
    m_config.batchIntervalSeconds = 300;
    m_config.maxDevices = 6;
    m_config.maxPowerCapacity = 2000.0;
}

BatchManager::~BatchManager() {
}

void BatchManager::setConfig(const BatchConfig& config) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_config = config;
}

BatchConfig BatchManager::getConfig() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_config;
}

std::string BatchManager::createBatch(
    const std::vector<std::string>& deviceIds,
    const std::vector<std::string>& taskIds) {
    
    if (deviceIds.empty() || taskIds.empty()) {
        return "";
    }
    
    // 检查设备数量限制
    if (!checkDeviceCount(deviceIds)) {
        return "";
    }
    
    BatchInfo batch;
    batch.batchId = generateBatchId();
    batch.deviceIds = deviceIds;
    batch.taskIds = taskIds;
    batch.status = BatchStatus::Pending;
    batch.createdAt = std::chrono::system_clock::now();
    
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_batches[batch.batchId] = batch;
    }
    
    return batch.batchId;
}

bool BatchManager::canStartNewBatch() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 检查当前运行的设备数量
    int runningCount = countRunningDevices();
    if (runningCount >= m_config.maxConcurrentDevices) {
        return false;
    }
    
    // 检查批次间隔
    return canStartNextBatch();
}

bool BatchManager::startBatch(const std::string& batchId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_batches.find(batchId);
    if (it == m_batches.end()) {
        return false;
    }
    
    // 检查是否可以启动
    int runningCount = countRunningDevices();
    if (runningCount + static_cast<int>(it->second.deviceIds.size()) > m_config.maxConcurrentDevices) {
        return false;
    }
    
    if (!canStartNextBatch()) {
        return false;
    }
    
    it->second.status = BatchStatus::Running;
    it->second.startedAt = std::chrono::system_clock::now();
    
    return true;
}

void BatchManager::completeBatch(const std::string& batchId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_batches.find(batchId);
    if (it != m_batches.end()) {
        it->second.status = BatchStatus::Completed;
        it->second.completedAt = std::chrono::system_clock::now();
        
        // 记录完成时间，用于批次间隔计算
        m_batchCompletionTimes[batchId] = std::chrono::system_clock::now();
    }
}

void BatchManager::failBatch(const std::string& batchId, const std::string& errorMessage) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_batches.find(batchId);
    if (it != m_batches.end()) {
        it->second.status = BatchStatus::Failed;
        it->second.completedAt = std::chrono::system_clock::now();
    }
}

BatchInfo BatchManager::getBatchInfo(const std::string& batchId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_batches.find(batchId);
    if (it != m_batches.end()) {
        return it->second;
    }
    
    BatchInfo empty;
    empty.batchId = "";
    return empty;
}

std::vector<BatchInfo> BatchManager::getAllBatches() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<BatchInfo> batches;
    batches.reserve(m_batches.size());
    
    for (const auto& pair : m_batches) {
        batches.push_back(pair.second);
    }
    
    return batches;
}

std::vector<BatchInfo> BatchManager::getRunningBatches() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<BatchInfo> batches;
    
    for (const auto& pair : m_batches) {
        if (pair.second.status == BatchStatus::Running) {
            batches.push_back(pair.second);
        }
    }
    
    return batches;
}

bool BatchManager::canStartNextBatch() const {
    if (m_batchCompletionTimes.empty()) {
        return true;
    }
    
    auto now = std::chrono::system_clock::now();
    auto interval = std::chrono::seconds(m_config.batchIntervalSeconds);
    
    // 检查最近的批次完成时间
    for (const auto& pair : m_batchCompletionTimes) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            now - pair.second
        );
        
        if (elapsed < interval) {
            return false;
        }
    }
    
    return true;
}

int BatchManager::getCurrentRunningDeviceCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return countRunningDevices();
}

bool BatchManager::checkDeviceCount(const std::vector<std::string>& deviceIds) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // 检查设备数量是否超过限制
    if (static_cast<int>(deviceIds.size()) > m_config.maxDevices) {
        return false;
    }
    
    // 检查当前运行的设备数量
    int runningCount = countRunningDevices();
    if (runningCount + static_cast<int>(deviceIds.size()) > m_config.maxConcurrentDevices) {
        return false;
    }
    
    return true;
}

std::string BatchManager::generateBatchId() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);
    
    std::stringstream ss;
    ss << "batch_" << std::put_time(std::localtime(&time), "%Y%m%d_%H%M%S")
       << "_" << dis(gen);
    
    return ss.str();
}

int BatchManager::countRunningDevices() const {
    int count = 0;
    
    for (const auto& pair : m_batches) {
        if (pair.second.status == BatchStatus::Running) {
            count += static_cast<int>(pair.second.deviceIds.size());
        }
    }
    
    return count;
}

} // namespace DeviceManager

