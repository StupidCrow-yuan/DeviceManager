#pragma once

#include <string>
#include <vector>
#include <map>
#include <fstream>

namespace DeviceManager {

/**
 * @brief 虚拟G-code解析器
 * 
 * 用于解析G-code文件，提取打印信息：
 * - 总层数
 * - 预计打印时间
 * - 打印参数（温度、速度等）
 * 
 * 这是一个简化实现，用于虚拟设备模拟
 */
class VirtualGCodeParser {
public:
    struct GCodeInfo {
        int totalLayers = 0;           // 总层数
        double estimatedTimeMinutes = 0.0; // 预计打印时间（分钟）
        double bedTemperature = 60.0;  // 热床温度
        double nozzleTemperature = 210.0; // 喷嘴温度
        double printSpeed = 50.0;      // 打印速度（mm/s）
        double layerHeight = 0.2;      // 层高（mm）
        double totalHeight = 0.0;      // 总高度（mm）
        std::vector<std::string> layerMarkers; // 层标记行
    };
    
    /**
     * @brief 解析G-code文件
     * @param filePath 文件路径
     * @return 解析结果
     */
    static GCodeInfo parse(const std::string& filePath);
    
    /**
     * @brief 解析G-code内容（字符串）
     */
    static GCodeInfo parseContent(const std::string& content);
    
    /**
     * @brief 估算打印时间（基于层数和速度）
     */
    static double estimatePrintTime(int layers, double layerHeight, double printSpeed);

private:
    static void parseLine(const std::string& line, GCodeInfo& info);
    static bool isLayerMarker(const std::string& line);
    static double extractTemperature(const std::string& line, const std::string& prefix);
    static double extractValue(const std::string& line, char code);
};

} // namespace DeviceManager

