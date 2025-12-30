#include "device/VirtualGCodeParser.h"
#include <sstream>
#include <algorithm>
#include <regex>

namespace DeviceManager {

VirtualGCodeParser::GCodeInfo VirtualGCodeParser::parse(const std::string& filePath) {
    GCodeInfo info;
    
    std::ifstream file(filePath);
    if (!file.is_open()) {
        // 如果文件不存在，返回默认值（用于虚拟设备）
        info.totalLayers = 100; // 默认100层
        info.estimatedTimeMinutes = 60.0; // 默认60分钟
        return info;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        parseLine(line, info);
    }
    
    // 如果没有找到层标记，估算层数
    if (info.totalLayers == 0 && info.totalHeight > 0) {
        info.totalLayers = static_cast<int>(info.totalHeight / info.layerHeight);
    }
    
    // 估算打印时间
    if (info.estimatedTimeMinutes == 0.0 && info.totalLayers > 0) {
        info.estimatedTimeMinutes = estimatePrintTime(
            info.totalLayers, info.layerHeight, info.printSpeed
        );
    }
    
    return info;
}

VirtualGCodeParser::GCodeInfo VirtualGCodeParser::parseContent(const std::string& content) {
    GCodeInfo info;
    
    std::istringstream iss(content);
    std::string line;
    while (std::getline(iss, line)) {
        parseLine(line, info);
    }
    
    if (info.totalLayers == 0 && info.totalHeight > 0) {
        info.totalLayers = static_cast<int>(info.totalHeight / info.layerHeight);
    }
    
    if (info.estimatedTimeMinutes == 0.0 && info.totalLayers > 0) {
        info.estimatedTimeMinutes = estimatePrintTime(
            info.totalLayers, info.layerHeight, info.printSpeed
        );
    }
    
    return info;
}

void VirtualGCodeParser::parseLine(const std::string& line, GCodeInfo& info) {
    // 转换为大写以便匹配
    std::string upperLine = line;
    std::transform(upperLine.begin(), upperLine.end(), upperLine.begin(), ::toupper);
    
    // 移除注释
    size_t commentPos = upperLine.find(';');
    if (commentPos != std::string::npos) {
        upperLine = upperLine.substr(0, commentPos);
    }
    
    // 检查层标记
    if (isLayerMarker(upperLine)) {
        info.totalLayers++;
        info.layerMarkers.push_back(line);
    }
    
    // 提取温度
    if (upperLine.find("M104") != std::string::npos || 
        upperLine.find("M109") != std::string::npos) {
        double temp = extractTemperature(upperLine, "S");
        if (temp > 0) {
            info.nozzleTemperature = temp;
        }
    }
    
    if (upperLine.find("M140") != std::string::npos || 
        upperLine.find("M190") != std::string::npos) {
        double temp = extractTemperature(upperLine, "S");
        if (temp > 0) {
            info.bedTemperature = temp;
        }
    }
    
    // 提取Z高度
    double z = extractValue(upperLine, 'Z');
    if (z > info.totalHeight) {
        info.totalHeight = z;
    }
    
    // 提取打印速度
    double f = extractValue(upperLine, 'F');
    if (f > 0) {
        info.printSpeed = f / 60.0; // 转换为mm/s
    }
    
    // 提取层高（从注释中）
    if (upperLine.find("LAYER_HEIGHT") != std::string::npos) {
        std::regex regex(R"((\d+\.?\d*))");
        std::smatch match;
        if (std::regex_search(line, match, regex)) {
            info.layerHeight = std::stod(match.str());
        }
    }
}

bool VirtualGCodeParser::isLayerMarker(const std::string& line) {
    // 常见的层标记模式
    return line.find("LAYER:") != std::string::npos ||
           line.find("LAYER_") != std::string::npos ||
           line.find(";LAYER:") != std::string::npos ||
           (line.find("G0") != std::string::npos && line.find("Z") != std::string::npos);
}

double VirtualGCodeParser::extractTemperature(const std::string& line, const std::string& prefix) {
    size_t pos = line.find(prefix);
    if (pos == std::string::npos) {
        return 0.0;
    }
    
    pos += prefix.length();
    std::string valueStr;
    while (pos < line.length() && 
           (std::isdigit(line[pos]) || line[pos] == '.' || line[pos] == '-')) {
        valueStr += line[pos];
        pos++;
    }
    
    if (!valueStr.empty()) {
        try {
            return std::stod(valueStr);
        } catch (...) {
            return 0.0;
        }
    }
    
    return 0.0;
}

double VirtualGCodeParser::extractValue(const std::string& line, char code) {
    size_t pos = line.find(code);
    if (pos == std::string::npos || pos + 1 >= line.length()) {
        return 0.0;
    }
    
    pos++; // 跳过代码字符
    std::string valueStr;
    while (pos < line.length() && 
           (std::isdigit(line[pos]) || line[pos] == '.' || line[pos] == '-')) {
        valueStr += line[pos];
        pos++;
    }
    
    if (!valueStr.empty()) {
        try {
            return std::stod(valueStr);
        } catch (...) {
            return 0.0;
        }
    }
    
    return 0.0;
}

double VirtualGCodeParser::estimatePrintTime(int layers, double layerHeight, double printSpeed) {
    if (layers <= 0 || printSpeed <= 0) {
        return 60.0; // 默认60分钟
    }
    
    // 简化估算：假设每层平均打印时间
    double timePerLayer = (layerHeight * 1000) / printSpeed; // 秒
    double totalTime = timePerLayer * layers; // 秒
    
    // 添加预热、移动等额外时间（20%）
    totalTime *= 1.2;
    
    return totalTime / 60.0; // 转换为分钟
}

} // namespace DeviceManager

