#pragma once

#include "IDevice.h"
#include "VirtualGCodeParser.h"
#include "../common/types.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>
#include <memory>

namespace DeviceManager {

/**
 * @brief 虚拟设备实现
 * 
 * 用于模拟真实设备，支持FDM、UV和Hybrid类型
 * 可以模拟温度变化、打印进度、错误等
 */
class VirtualDevice : public IDevice {
public:
    VirtualDevice(const DeviceInfo& info);
    virtual ~VirtualDevice();
    
    // IDevice 接口实现
    DeviceInfo getInfo() const override;
    DeviceState getState() const override;
    DeviceType getType() const override;
    
    bool connect() override;
    void disconnect() override;
    bool isOnline() const override;
    
    std::future<bool> startPrint(const std::string& filePath) override;
    bool pausePrint() override;
    bool resumePrint() override;
    bool cancelPrint() override;
    double getPrintProgress() const override;
    
    bool setBedTemperature(double temperature) override;
    bool setNozzleTemperature(double temperature) override;
    std::future<bool> preheat(double bedTemp, double nozzleTemp) override;
    
    bool controlCuringLamp(bool on, double intensity = 100.0) override;
    bool controlPlatform(bool raised, double height = 0.0) override;
    double getInkLevel() const override;
    
    void registerStateCallback(StateChangeCallback callback) override;
    void startMonitoring() override;
    void stopMonitoring() override;
    
    bool executeCommand(const std::string& command, const std::map<std::string, std::string>& params) override;
    
    // 多喷头支持
    std::vector<PrintheadInfo> getPrintheads() const override;
    bool switchPrinthead(const std::string& printheadId) override;
    std::string getActivePrinthead() const override;
    std::future<bool> executeMultiPrintheadGCode(const std::string& gcode) override;
    
    // 虚拟设备特定方法
    /**
     * @brief 模拟设备错误
     */
    void simulateError(ErrorCode errorCode);
    
    /**
     * @brief 清除错误
     */
    void clearError();
    
    /**
     * @brief 设置模拟打印速度（用于测试）
     */
    void setSimulationSpeed(double speedMultiplier);
    
    /**
     * @brief 获取当前打印层数
     */
    int getCurrentLayer() const;
    
    /**
     * @brief 获取预计剩余时间（秒）
     */
    double getEstimatedRemainingTime() const;
    
    /**
     * @brief 获取G-code信息
     */
    VirtualGCodeParser::GCodeInfo getGCodeInfo() const;

private:
    DeviceInfo m_info;
    mutable std::mutex m_stateMutex;
    DeviceState m_state;
    
    std::atomic<bool> m_connected{false};
    std::atomic<bool> m_monitoring{false};
    std::thread m_monitorThread;
    std::thread m_simulationThread;
    
    StateChangeCallback m_stateCallback;
    
    // 打印模拟
    std::atomic<bool> m_printing{false};
    std::atomic<bool> m_paused{false};
    std::atomic<double> m_printProgress{0.0};
    std::string m_currentFilePath;
    double m_simulationSpeed = 1.0; // 模拟速度倍数
    
    // G-code信息
    VirtualGCodeParser::GCodeInfo m_currentGCodeInfo;
    int m_currentLayer = 0;
    double m_estimatedTotalTime = 0.0; // 预计总时间（秒）
    std::chrono::steady_clock::time_point m_printStartTime;
    
    // 温度模拟
    std::atomic<double> m_targetBedTemp{0.0};
    std::atomic<double> m_targetNozzleTemp{0.0};
    
    // UV设备模拟
    std::atomic<bool> m_curingLampOn{false};
    std::atomic<double> m_curingLampIntensity{0.0};
    std::atomic<double> m_inkLevel{100.0};
    std::atomic<bool> m_platformRaised{false};
    std::atomic<double> m_platformHeight{0.0};
    
    // 随机数生成器（用于模拟真实设备的不确定性）
    std::mt19937 m_rng;
    std::uniform_real_distribution<double> m_tempNoise{-2.0, 2.0};
    
    // 多喷头支持
    mutable std::mutex m_printheadsMutex;
    std::vector<PrintheadInfo> m_printheads;
    std::string m_activePrintheadId;
    
    // 内部方法
    void monitorLoop();
    void simulationLoop();
    void updateState();
    void notifyStateChange();
    void initializePrintheads();
    
    // 温度模拟
    void simulateTemperature(double& current, double target, double rate = 2.0);
    
    // 打印进度模拟
    void simulatePrintProgress();
};

} // namespace DeviceManager

