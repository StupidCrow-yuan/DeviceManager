#pragma once

#include <string>
#include <vector>
#include <memory>
#include <future>
#include <map>

namespace RIPEngine {

// 2D到2.5D映射参数
struct Mapping2DTo2_5DParams {
    std::string projectionType = "cylindrical"; // 投影类型：cylindrical/spherical/planar
    double radius = 50.0;                      // 投影半径（mm）
    double height = 100.0;                     // 投影高度（mm）
    double depth = 0.1;                        // 深度（mm）
    bool generateNormals = true;              // 生成法向
};

// 色彩管理参数
struct ColorManagementParams {
    std::string iccProfile = "ISOCoated_v2";  // ICC Profile
    bool convertToCMYK = true;                // 转换为CMYK
    bool generateWhiteChannel = true;         // 生成白墨通道
    double whiteThreshold = 0.1;              // 白墨阈值
};

// 光栅化参数
struct RasterizationParams {
    int dpi = 1440;                           // DPI（180-2880）
    bool enableEdgeDetection = true;          // 边缘检测
    std::string edgeAlgorithm = "Canny";      // 边缘算法：Canny/Sobel
    bool enableImageSegmentation = true;      // 图像分割
    bool enableHalftoning = true;             // 加网
    std::string halftoneType = "AM";          // 加网类型：AM/FM/hybrid
};

// 量化参数
struct QuantizationParams {
    int outputBits = 2;                       // 输出位数（2-bit = 4级）
    std::string ditherAlgorithm = "Floyd-Steinberg"; // 抖动算法
    bool enableCompression = true;            // 启用压缩
};

// 分色参数
struct SeparationParams {
    bool separateChannels = true;             // 分离通道
    std::vector<std::string> channels = {"C", "M", "Y", "K", "W"}; // 通道列表
    bool applyDeviceAlignment = true;         // 设备对齐
    double nozzleOffsetX = 0.0;               // X偏移
    double nozzleOffsetY = 0.0;               // Y偏移
    double platformMargin = 5.0;              // 平台边距（mm）
};

// RIP结果
struct RIPResult {
    bool success = false;
    std::string outputPath;                   // 输出文件路径
    std::string errorMessage;                 // 错误信息
    std::map<std::string, std::string> channelFiles; // 各通道文件路径
    double estimatedPrintTime = 0.0;          // 预计打印时间（分钟）
    std::string previewImagePath;             // 预览图路径
};

/**
 * @brief UV RIP引擎接口
 * 
 * 此接口由UV RIP Engine实现，提供UV图像处理和打印指令生成功能
 */
class IUVRIPEngine {
public:
    virtual ~IUVRIPEngine() = default;
    
    // ========== 2D → 2.5D映射 ==========
    
    /**
     * @brief 将2D图像映射到3D表面
     * @param imagePath 输入图像路径（SVG/PNG）
     * @param outputPath 输出模型路径
     * @param params 映射参数
     * @return 是否成功
     */
    virtual std::future<bool> map2DTo2_5D(
        const std::string& imagePath,
        const std::string& outputPath,
        const Mapping2DTo2_5DParams& params
    ) = 0;
    
    // ========== 色彩管理 ==========
    
    /**
     * @brief 加载ICC Profile
     * @param profilePath ICC Profile路径
     * @return 是否成功
     */
    virtual bool loadICCProfile(const std::string& profilePath) = 0;
    
    /**
     * @brief RGB转CMYK
     * @param inputPath RGB图像路径
     * @param outputPath CMYK图像输出路径
     * @param params 色彩管理参数
     * @return 是否成功
     */
    virtual std::future<bool> convertRGBToCMYK(
        const std::string& inputPath,
        const std::string& outputPath,
        const ColorManagementParams& params
    ) = 0;
    
    /**
     * @brief 生成白墨通道
     * @param inputPath 输入图像路径
     * @param outputPath 白墨通道输出路径
     * @param threshold 白墨阈值
     * @return 是否成功
     */
    virtual std::future<bool> generateWhiteChannel(
        const std::string& inputPath,
        const std::string& outputPath,
        double threshold = 0.1
    ) = 0;
    
    // ========== 光栅化处理 ==========
    
    /**
     * @brief 光栅化处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param params 光栅化参数
     * @return 是否成功
     */
    virtual std::future<bool> rasterize(
        const std::string& inputPath,
        const std::string& outputPath,
        const RasterizationParams& params
    ) = 0;
    
    /**
     * @brief 边缘检测
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param algorithm 算法（Canny/Sobel）
     * @return 是否成功
     */
    virtual std::future<bool> detectEdges(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& algorithm = "Canny"
    ) = 0;
    
    /**
     * @brief 图像分割
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @return 是否成功
     */
    virtual std::future<bool> segmentImage(
        const std::string& inputPath,
        const std::string& outputPath
    ) = 0;
    
    /**
     * @brief 加网处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param halftoneType 加网类型
     * @return 是否成功
     */
    virtual std::future<bool> applyHalftoning(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& halftoneType = "AM"
    ) = 0;
    
    // ========== 量化与压缩 ==========
    
    /**
     * @brief 量化处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param params 量化参数
     * @return 是否成功
     */
    virtual std::future<bool> quantize(
        const std::string& inputPath,
        const std::string& outputPath,
        const QuantizationParams& params
    ) = 0;
    
    /**
     * @brief 应用抖动算法
     * @param inputPath 输入图像路径
     * @param outputPath 输出路径
     * @param algorithm 抖动算法
     * @return 是否成功
     */
    virtual std::future<bool> applyDithering(
        const std::string& inputPath,
        const std::string& outputPath,
        const std::string& algorithm = "Floyd-Steinberg"
    ) = 0;
    
    // ========== 分色与设备适配 ==========
    
    /**
     * @brief 分色处理
     * @param inputPath 输入图像路径
     * @param outputPath 输出目录
     * @param params 分色参数
     * @return 各通道文件路径
     */
    virtual std::future<std::map<std::string, std::string>> separateChannels(
        const std::string& inputPath,
        const std::string& outputPath,
        const SeparationParams& params
    ) = 0;
    
    /**
     * @brief 设备对齐补偿
     * @param channelPath 通道文件路径
     * @param outputPath 输出路径
     * @param offsetX X偏移
     * @param offsetY Y偏移
     * @return 是否成功
     */
    virtual std::future<bool> applyDeviceAlignment(
        const std::string& channelPath,
        const std::string& outputPath,
        double offsetX,
        double offsetY
    ) = 0;
    
    // ========== 完整RIP流程 ==========
    
    /**
     * @brief 完整RIP流程
     * @param inputPath 输入图像路径
     * @param outputPath 输出目录
     * @param mappingParams 映射参数
     * @param colorParams 色彩管理参数
     * @param rasterParams 光栅化参数
     * @param quantParams 量化参数
     * @param sepParams 分色参数
     * @return RIP结果
     */
    virtual std::future<RIPResult> process(
        const std::string& inputPath,
        const std::string& outputPath,
        const Mapping2DTo2_5DParams& mappingParams,
        const ColorManagementParams& colorParams,
        const RasterizationParams& rasterParams,
        const QuantizationParams& quantParams,
        const SeparationParams& sepParams
    ) = 0;
};

} // namespace RIPEngine

